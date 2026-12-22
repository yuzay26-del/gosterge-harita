// Gosterge harita guncelleyici. Bir kez calisir ve cikar: surum.json'a bakar, yeni harita varsa indirir,
// ozetini ve yapisini dogrular, eskisinin yerine tek hamlede koyar. Hata olursa eski harita aynen kalir.
// Kullanim: guncelle ADRES HARITA [ULKE]   ULKE yoksa Hollanda resmi haritasi (surum.json), varsa ULKE.json
// cikis: 0 guncel/guncellendi, 1 hata, 3 internet yok
package main

import (
	"bufio"
	"compress/gzip"
	"context"
	"crypto/sha256"
	"encoding/binary"
	"encoding/hex"
	"encoding/json"
	"errors"
	"fmt"
	"io"
	"net"
	"net/http"
	"net/url"
	"os"
	"os/exec"
	"path/filepath"
	"regexp"
	"sort"
	"strings"
	"syscall"
	"time"

	_ "golang.org/x/crypto/x509roots/fallback"
)

type surum struct {
	Tarih    uint32 `json:"tarih"`
	Boyut    int64  `json:"boyut"`
	Sha      string `json:"sha256"`
	GzBoyut  int64  `json:"gz_boyut"`
	GzSha    string `json:"gz_sha256"`
	Ulke     string `json:"ulke"`
	Dosya    string `json:"dosya"`
}

const nx, ny = 580, 660

func cik(k int, f string, a ...any) { fmt.Printf(f+"\n", a...); os.Exit(k) }

func istemci() *http.Client {
	dns := []string{}
	for _, p := range []string{"net.dns1", "net.dns2"} { // Android'de resolv.conf yok
		if o, e := exec.Command("/system/bin/getprop", p).Output(); e == nil {
			if ip := net.ParseIP(strings.TrimSpace(string(o))); ip != nil { dns = append(dns, net.JoinHostPort(ip.String(), "53")) }
		}
	}
	dns = append(dns, "1.1.1.1:53", "8.8.8.8:53")
	i := 0
	var d net.Dialer
	d.Timeout = 10 * time.Second
	if _, e := os.Stat("/system/bin/getprop"); e == nil {
		d.Resolver = &net.Resolver{PreferGo: true, Dial: func(c context.Context, ag, _ string) (net.Conn, error) {
			h := dns[i%len(dns)]; i++
			return (&net.Dialer{Timeout: 4 * time.Second}).DialContext(c, ag, h)
		}}
	}
	return &http.Client{Transport: &http.Transport{Proxy: http.ProxyFromEnvironment, DialContext: d.DialContext, TLSHandshakeTimeout: 15 * time.Second, ResponseHeaderTimeout: 20 * time.Second},
		CheckRedirect: func(r *http.Request, v []*http.Request) error {
			if len(v) > 5 || (r.URL.Scheme != "https" && v[0].URL.Scheme == "https") { return errors.New("guvensiz yonlendirme") }
			return nil
		}}
}

func tarihi(y string) uint32 {
	f, e := os.Open(y); if e != nil { return 0 }
	defer f.Close()
	b := make([]byte, 16)
	if _, e = io.ReadFull(f, b); e != nil || (string(b[:4]) != "ZFH1" && string(b[:4]) != "ZFH2") { return 0 }
	return binary.LittleEndian.Uint32(b[4:])
}

// dosyanin ozeti ve harita yapisi
func dogrula(y string, s surum) error {
	f, e := os.Open(y); if e != nil { return e }
	defer f.Close()
	h := sha256.New(); r := io.TeeReader(f, h)
	u := binary.LittleEndian.Uint32
	b := make([]byte, 16)
	if _, e = io.ReadFull(r, b); e != nil { return e }
	X, Y, bas := int64(u(b[8:])), int64(u(b[12:])), int64(16)
	if s.Ulke == "" {
		if string(b[:4]) != "ZFH1" || X != nx || Y != ny { return errors.New("harita basligi yanlis") }
	} else {
		k := make([]byte, 16); bas = 32
		if _, e = io.ReadFull(r, k); e != nil { return e }
		if string(b[:4]) != "ZFH2" || string(k[8:10]) != s.Ulke || X < 1 || Y < 1 || X >= 20000 || Y >= 20000 || X*Y > 25000000 { return errors.New("harita basligi yanlis") }
	}
	if u(b[4:]) != s.Tarih { return errors.New("harita tarihi yanlis") }
	br := bufio.NewReaderSize(r, 1<<16)
	on := uint32(0)
	for i := int64(0); i <= X*Y; i++ {
		if _, e = io.ReadFull(br, b[:4]); e != nil { return e }
		v := u(b); if v < on { return errors.New("harita dizini bozuk") }; on = v
	}
	n, e := io.Copy(io.Discard, br); if e != nil { return e }
	if n != int64(on)*12 || n+bas+4*(X*Y+1) != s.Boyut { return errors.New("harita boyutu yanlis") }
	if hex.EncodeToString(h.Sum(nil)) != s.Sha { return errors.New("harita ozeti yanlis") }
	return nil
}

func ozet(y string) string {
	f, e := os.Open(y); if e != nil { return "" }
	defer f.Close()
	h := sha256.New(); if _, e = io.Copy(h, f); e != nil { return "" }
	return hex.EncodeToString(h.Sum(nil))
}

// yarim kalan indirmeye kaldigi yerden devam eder; en cok ~1 MB/sn
func indir(c *http.Client, u, y string, s surum) error {
	f, e := os.OpenFile(y, os.O_CREATE|os.O_WRONLY|os.O_APPEND, 0600); if e != nil { return e }
	defer f.Close()
	var var_ int64
	if st, e := f.Stat(); e == nil { var_ = st.Size() }
	if var_ == s.GzBoyut { return nil }
	if var_ > s.GzBoyut { f.Truncate(0); var_ = 0 }
	q, _ := http.NewRequest("GET", u, nil)
	if var_ > 0 { q.Header.Set("Range", fmt.Sprintf("bytes=%d-", var_)) }
	ctx, iptal := context.WithCancel(context.Background()); defer iptal()
	r, e := c.Do(q.WithContext(ctx)); if e != nil { return e }
	defer r.Body.Close()
	switch {
	case r.StatusCode == 200: if var_ > 0 { f.Truncate(0); var_ = 0 }
	case r.StatusCode == 206 && var_ > 0 && strings.HasPrefix(r.Header.Get("Content-Range"), fmt.Sprintf("bytes %d-", var_)):
	default: return fmt.Errorf("sunucu yaniti %d", r.StatusCode)
	}
	b := make([]byte, 64<<10)
	for {
		dur := time.AfterFunc(30*time.Second, iptal) // baglanti takilirsa birak
		n, e := r.Body.Read(b); dur.Stop()
		if n > 0 {
			if var_ += int64(n); var_ > s.GzBoyut { return errors.New("dosya beklenenden buyuk") }
			if _, e := f.Write(b[:n]); e != nil { return e }
			time.Sleep(time.Duration(n) * time.Microsecond)
		}
		if e == io.EOF { break }
		if e != nil { return e }
	}
	if var_ != s.GzBoyut { return errors.New("indirme yarim kaldi, devam edilecek") }
	return f.Sync()
}

// yer acmak icin en eski ulke haritasindan baslayarak siler; Hollanda ve indirilen ulke kalir (hepsi yeniden indirilebilir)
func yerac(harita string, ulke string, gerek uint64) bool {
	k := filepath.Dir(harita)
	bos := func() bool { var d syscall.Statfs_t; return syscall.Statfs(k, &d) != nil || uint64(d.Bavail)*uint64(d.Bsize) >= gerek }
	if bos() || ulke == "" { return bos() }
	l, _ := filepath.Glob(k + "/[A-Z][A-Z].dat")
	sort.Slice(l, func(a, b int) bool { x, _ := os.Stat(l[a]); y, _ := os.Stat(l[b]); return x != nil && y != nil && x.ModTime().Before(y.ModTime()) })
	for _, y := range l {
		if y == harita { continue }
		os.Remove(y); if bos() { return true }
	}
	return bos()
}

func main() {
	if len(os.Args) > 2 && (os.Args[1] == "park" || os.Args[1] == "park-dene") { park(os.Args) }
	if len(os.Args) != 3 && len(os.Args) != 4 { cik(1, "kullanim: guncelle ADRES HARITA [ULKE]") }
	ulke, bilgi := "", "surum.json"
	if len(os.Args) == 4 { ulke = os.Args[3]; bilgi = ulke + ".json"; if !regexp.MustCompile("^[A-Z]{2}$").MatchString(ulke) { cik(1, "ulke kodu gecersiz") } }
	adres, harita := strings.TrimRight(os.Args[1], "/"), os.Args[2]
	u, e := url.Parse(adres)
	if e != nil || (u.Scheme != "https" && u.Hostname() != "127.0.0.1") { cik(1, "adres https olmali") }
	syscall.Setpriority(syscall.PRIO_PROCESS, 0, 19)
	c := istemci()
	ctx, iptal := context.WithTimeout(context.Background(), 45*time.Second)
	q, _ := http.NewRequestWithContext(ctx, "GET", adres+"/"+bilgi, nil)
	r, e := c.Do(q)
	if e != nil { iptal(); cik(3, "internet yok ya da sunucuya ulasilamadi: %v", e) }
	b, e := io.ReadAll(io.LimitReader(r.Body, 4096)); r.Body.Close(); iptal()
	if r.StatusCode == 404 && ulke != "" { cik(1, "%s icin harita yok", ulke) }
	if r.StatusCode != 200 || e != nil { cik(1, "surum bilgisi alinamadi (%d)", r.StatusCode) }
	var s surum
	az, cok, dosya := int64(20e6), int64(120e6), "hiz.dat.gz"
	if ulke != "" { az, cok, dosya = 100, 900e6, "" }
	if json.Unmarshal(b, &s) != nil || s.Tarih < 20200101 || s.Tarih > 21000101 || s.Boyut < az || s.Boyut > cok || s.GzBoyut < az/2 || s.GzBoyut > cok || len(s.Sha) != 64 || len(s.GzSha) != 64 || s.Ulke != ulke { cik(1, "surum bilgisi gecersiz") }
	if ulke != "" { dosya = fmt.Sprintf("%s-%d.dat.gz", ulke, s.Tarih); if s.Dosya != dosya { cik(1, "surum bilgisi gecersiz") } }
	eski := tarihi(harita)
	gz, yeni := harita+".indir", harita+".yeni"
	if s.Tarih <= eski { os.Remove(gz); os.Remove(yeni); cik(0, "guncel %d", eski) }
	if !yerac(harita, ulke, uint64(s.Boyut+s.GzBoyut)+300e6) { cik(1, "teypte yer yok (%d MB gerekli)", (s.Boyut+s.GzBoyut)/1e6+300) }
	if e = indir(c, adres+"/"+dosya, gz, s); e != nil { cik(3, "indirilemedi: %v", e) }
	if ozet(gz) != s.GzSha { os.Remove(gz); cik(1, "indirilen dosya bozuk, silindi") }
	e = func() error {
		g, e := os.Open(gz); if e != nil { return e }
		defer g.Close()
		z, e := gzip.NewReader(g); if e != nil { return e }
		o, e := os.OpenFile(yeni, os.O_CREATE|os.O_TRUNC|os.O_WRONLY, 0600); if e != nil { return e }
		defer o.Close()
		if _, e = io.Copy(o, io.LimitReader(z, s.Boyut+1)); e != nil { return e }
		return o.Sync()
	}()
	if e == nil { e = dogrula(yeni, s) }
	os.Remove(gz)
	if e != nil { os.Remove(yeni); cik(1, "yeni harita reddedildi: %v", e) }
	if e = os.Rename(yeni, harita); e != nil { os.Remove(yeni); cik(1, "degistirilemedi: %v", e) }
	syscall.Sync()
	cik(0, "guncellendi %d -> %d", eski, s.Tarih)
}
