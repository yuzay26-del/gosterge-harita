package main

import (
	"bytes"
	"context"
	"encoding/json"
	"errors"
	"fmt"
	"io"
	"net/http"
	"net/url"
	"os"
	"regexp"
	"strconv"
	"strings"
	"time"
)

// Park konumu. AYAR: 1. satir bot anahtari, 2. satir sohbet numarasi.
//   guncelle park AYAR YER      YER = "enlem boylam dogruluk"; AYAR.msg'deki tek konum mesajini yerinde gunceller, yoksa sessiz gonderir
//   guncelle park-dene AYAR     teypten deneme yazisi gonderir
// cikis: 0 gitti, 1 gecici hata, 3 internet yok, 4 ayar gecersiz (tekrar denemek bosuna). Anahtar hicbir ciktiya yazilmaz.
type cevap struct {
	Ok     bool   `json:"ok"`
	Kod    int    `json:"error_code"`
	Aciklama string `json:"description"`
	Sonuc  json.RawMessage `json:"result"`
}

func park(a []string) {
	b, e := os.ReadFile(a[2]); if e != nil { cik(4, "Telegram ayari yok") }
	s := strings.Fields(string(b))
	if len(s) < 2 || !regexp.MustCompile(`^\d{5,15}:[A-Za-z0-9_-]{20,80}$`).MatchString(s[0]) || !regexp.MustCompile(`^-?\d+$`).MatchString(s[1]) { cik(4, "Telegram ayari gecersiz") }
	kok := "https://api.telegram.org"
	if len(s) > 2 { if u, e := url.Parse(s[2]); e == nil && u.Hostname() == "127.0.0.1" { kok = s[2] } } // yalniz sinama
	c := istemci()
	ctx, iptal := context.WithTimeout(context.Background(), 20*time.Second); defer iptal()
	cagir := func(m string, g map[string]any) cevap {
		g["chat_id"], _ = strconv.ParseInt(s[1], 10, 64)
		j, _ := json.Marshal(g)
		q, _ := http.NewRequestWithContext(ctx, "POST", kok+"/bot"+s[0]+"/"+m, bytes.NewReader(j)); q.Header.Set("Content-Type", "application/json")
		r, e := c.Do(q)
		if e != nil { var u *url.Error; if errors.As(e, &u) { e = u.Err }; cik(3, "internet yok ya da Telegram'a ulasilamadi: %v", e) } // url.Error adresi, yani anahtari icerir
		defer r.Body.Close()
		var v cevap
		x, _ := io.ReadAll(io.LimitReader(r.Body, 1<<16))
		if json.Unmarshal(x, &v) != nil { cik(1, "Telegram yaniti anlasilamadi (%d)", r.StatusCode) }
		if v.Kod == 401 || v.Kod == 403 || v.Kod == 404 { cik(4, "Telegram reddetti (%d): %s", v.Kod, v.Aciklama) }
		return v
	}
	if a[1] == "park-dene" {
		if v := cagir("sendMessage", map[string]any{"text": "Teyp bağlandı. Araç durdukça konumu buradaki tek mesajda güncellenecek."}); !v.Ok { cik(1, "gonderilemedi: %s", v.Aciklama) }
		cik(0, "gonderildi")
	}
	if len(a) != 4 { cik(1, "kullanim: guncelle park AYAR YER") }
	y, e := os.ReadFile(a[3]); if e != nil { cik(1, "konum dosyasi yok") }
	var la, lo, d float64
	if n, _ := fmt.Sscan(string(y), &la, &lo, &d); n != 3 || la < -90 || la > 90 || lo < -180 || lo > 180 { cik(1, "konum gecersiz") }
	g := func() map[string]any { return map[string]any{"latitude": la, "longitude": lo, "horizontal_accuracy": min(max(d, 1), 1500)} }
	msg := a[2] + ".msg"
	if b, e := os.ReadFile(msg); e == nil {
		if id, e := strconv.ParseInt(strings.TrimSpace(string(b)), 10, 64); e == nil {
			k := g(); k["message_id"] = id
			v := cagir("editMessageLiveLocation", k)
			if v.Ok || strings.Contains(v.Aciklama, "not modified") { cik(0, "guncellendi") }
			if v.Kod != 400 { cik(1, "guncellenemedi: %s", v.Aciklama) }
		} // 400: mesaj silinmis; yenisi gonderilir
	}
	k := g(); k["live_period"] = 0x7FFFFFFF; k["disable_notification"] = true
	v := cagir("sendLocation", k)
	if !v.Ok { cik(1, "gonderilemedi: %s", v.Aciklama) }
	var m struct { Id int64 `json:"message_id"` }
	if json.Unmarshal(v.Sonuc, &m) == nil && m.Id > 0 && os.WriteFile(msg+".t", []byte(fmt.Sprintln(m.Id)), 0600) == nil { os.Rename(msg+".t", msg) }
	cik(0, "gonderildi")
}
