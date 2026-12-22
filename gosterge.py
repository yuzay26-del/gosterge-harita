#!/usr/bin/env python3
"""GOSTERGE: arac ekranina calan sarkinin adini ve yolun azami hizini yazar.

Kullanim:  python3 gosterge.py                       (menu)
           python3 gosterge.py KOMUT [IP[:PORT]]
Komutlar:  kontrol   uygun mu diye bakar, hicbir sey degistirmez
           kur       kurar ya da kurulu olani yeniler
           guncelle  yeni surumu GitHub'dan alir (git pull) ve teybe kurar
           durum     calisiyor mu, hangi ulke, haritalar
           ulke      ulke haritasini simdi indirir:  gosterge.py ulke DE BE [IP]
           harita    Hollanda haritasina yeni surum var mi diye simdi bakar
           telegram  arac durunca konumunu Telegram'a gonderir (telegram-kapat: birakir, ayari siler)
           test | baslat | durdur | hiz-kapat | hiz-ac | kaldir
Ayrintili anlatim README.md dosyasinda. Limit bilgisi yardimcidir, levha her zaman esastir."""
import getpass, gzip, hashlib, json, lzma, os, re, secrets, shutil, subprocess, sys, tempfile, time, urllib.error, urllib.request
from pathlib import Path

KAYIT = Path.home() / ".gosterge-ip"
GECICI = "/data/local/tmp/gosterge"
BETIK = "/data/local/gosterge.sh"
PROG = "/data/local/gosterge_prog"            # GPS + harita ve medya oturumu okuyucu
HARITA = "/data/local/gosterge_hiz.dat"
KAPALI = "/data/local/gosterge_hiz.kapali"
SON = "/data/local/gosterge_son"
GUNCELLE = "/data/local/gosterge_guncelle"     # haftalik harita kontrolu
GUNCEL = "/data/local/gosterge_guncel"
TELEGRAM = "/data/local/gosterge_telegram"
ULKELER = "/data/local/gosterge_ulke"
DEPO = "https://github.com/yuzay26-del/gosterge-harita/releases"
KORUMA = "/data/local/gosterge_koruma"
YEDEK = "/data/local/gosterge_acilis.asil"
R = "/dev/gosterge"
KANCA = "/jancar/config/preinstall.sh"      # ureticinin acilista calistirdigi dosya
KANCA_CAGIRAN = "/system/bin/preinstall.sh"
PROTOKOLLER = ("SpOpelProtocol",)            # paketi gercek cihazda dogrulananlar
# Onceki zafira-* surumleri: kur ve kaldir bunlari temizler
ESKI = {"betik": "/data/local/zafira_oto.sh", "hiz": "/data/local/zafira_hiz", "koruma": "/data/local/zafira_koruma", "yedek": "/data/local/zafira_preinstall.asil", "R": "/dev/zafira_yazi"}
ESKI_BLOK = re.compile(rb"# ZAFIRA-BASLA[^\n]*\n.*?# ZAFIRA-BITTI\n", re.S)
BLOK = b"""# GOSTERGE-BASLA (kaldirmak icin: python3 gosterge.py kaldir)
[ -f /data/local/gosterge.sh ] && /system/bin/setsid /system/bin/sh /data/local/gosterge.sh calis </dev/null >/dev/null 2>&1 &
# GOSTERGE-BITTI
"""
DEVAM = b"setprop jancar.preinstall.continue 1\n"
TG_API, TG_EK = "https://api.telegram.org", ""
KOK = Path(__file__).resolve().parent
def parca(ad):
    try: return (KOK / "teyp" / ad).read_bytes()
    except OSError: sys.exit(f"teyp/{ad} eksik. gosterge.py tek basina calismaz; depoyu git clone ile al (README.md).")
TEYP = parca("gosterge.sh").decode()


def ozet(x): return hashlib.sha256(x.encode() if isinstance(x, str) else x).hexdigest()
def dur(m): sys.exit("\n" + m)
def sor(m): return input(m).strip()
def evet(m): return sor(m + " (EVET yaz): ").upper() == "EVET"
def kare(t):
    g = bytes([16, 0]) + t[:12].ljust(12).encode(); s = sum(g)
    return b"\xfd" + g + bytes([s >> 8, s & 255])


def adres_al(verilen):
    """IP her zaman elle girilir; Enter son kullanilani secer."""
    son = KAYIT.read_text().strip() if KAYIT.exists() else ""
    while True:
        a = verilen or sor("Teybin IP adresi" + (f" [Enter = {son}]" if son else " (ornek 192.168.1.50)") + ": ") or son
        m = re.fullmatch(r"(\d{1,3})\.(\d{1,3})\.(\d{1,3})\.(\d{1,3})(?::(\d{1,5}))?", a)
        if m:
            o = [int(x) for x in m.groups()[:4]]; port = int(m.group(5) or 5555)
            ozel = o[0] == 10 or (o[0] == 192 and o[1] == 168) or (o[0] == 172 and 16 <= o[1] <= 31)
            if max(o) < 256 and ozel and 0 < port < 65536:
                return ".".join(map(str, o)) + f":{port}"
        print("Gecersiz. Yalnizca yerel ag adresi kabul edilir: 10.x.x.x, 172.16-31.x.x, 192.168.x.x")
        if verilen: sys.exit(2)


class Teyp:
    def __init__(self, adres):
        self.t, self.kok = adres, None

    # --- baglanti ---
    def adb(self, *a, sure=40):
        try:
            p = subprocess.run(["adb", *a], stdin=subprocess.DEVNULL, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, timeout=sure)
            return p.stdout.decode("utf-8", "replace").replace("\r", "").strip()
        except subprocess.TimeoutExpired: return "ZAMAN ASIMI"
    def sh(self, k, sure=40): return self.adb("-s", self.t, "shell", k, sure=sure)
    def root(self, k, sure=40): return self.sh(self.kok + k, sure)
    def baglan(self):
        if not shutil.which("adb"): dur("adb yok. Once: pkg install android-tools")
        for i in range(15):
            d = self.adb("-s", self.t, "get-state", sure=10)
            if d == "device": break
            if "unauthorized" in d and i < 14: print("Teyp ekraninda ADB izin penceresini onayla...")
            else: self.adb("disconnect", self.t, sure=10)
            self.adb("connect", self.t, sure=10); time.sleep(2)
        else: dur(f"{self.t} adresine baglanilamadi. IP, ag ve teypteki ADB ayarini kontrol et.")
        KAYIT.write_text(self.t[:-5] if self.t.endswith(":5555") else self.t)
        for on in ("su 0 ", "su root ", ""):
            if "uid=0" in self.sh(on + "id"): self.kok = on; break

    # --- dosyalar ---
    def ozeti(self, y): return self.root(f"sha256sum {y}", 90)[:64]
    def ayni(self, y, o): return self.ozeti(y) == o or self.ozeti(y) == o
    def var(self, y): return self.root(f"ls -d {y}") == y
    def oku(self, y):
        """Baytlari birebir okur; ozet tutmazsa None."""
        try: x = subprocess.run(["adb", "-s", self.t, "exec-out", f"{self.kok}cat {y}"], stdin=subprocess.DEVNULL, stdout=subprocess.PIPE, stderr=subprocess.DEVNULL, timeout=40).stdout
        except subprocess.TimeoutExpired: return None
        return x if self.ozeti(y) == ozet(x) else None
    def gonder(self, x, ad, sure=60):
        x = x.encode() if isinstance(x, str) else x
        self.sh(f"mkdir -p {GECICI}")
        with tempfile.TemporaryDirectory() as g:
            (Path(g) / ad).write_bytes(x); self.adb("-s", self.t, "push", str(Path(g) / ad), f"{GECICI}/{ad}", sure=sure)
        if not self.ayni(f"{GECICI}/{ad}", ozet(x)): dur(f"Aktarim bozuk: {ad}. Kurulum durdu.")
    def diske_yaz(self):
        self.root("sync"); self.root("sh -c 'echo 3 > /proc/sys/vm/drop_caches'"); time.sleep(2)
    def temizle(self): self.sh(f"rm -rf {GECICI}")

    # --- calisan betik ---
    def pid(self, r=R, ad="gosterge.sh"):
        p = self.root(f"cat {r}/pid")
        return p if p.isdigit() and ad in self.root(f"cat /proc/{p}/cmdline") else None
    def durdur(self):
        for r, b, ad in ((R, BETIK, "gosterge.sh"), (ESKI["R"], ESKI["betik"], "zafira_oto")):
            if self.pid(r, ad):
                self.root(f"sh {b} durdur"); time.sleep(1)
                if self.pid(r, ad): return False
        return True
    def baslat(self, betik=BETIK, r=R, ad="gosterge.sh"):
        self.sh(f"{self.kok}setsid sh {betik} calis elle </dev/null >/dev/null 2>&1 &")
        for _ in range(6):
            time.sleep(2)
            if self.pid(r, ad): return True
        return False

    # --- uygunluk: marka/model degil, yetenek aranir ---
    def incele(self):
        s = []; ek = lambda ok, ad, not_="": s.append((ok, ad, not_))
        ek(self.kok is not None, "Yonetici (root) erisimi", "su calismiyor" if self.kok is None else "")
        if self.kok is None: return s, {}
        self.gonder(TEYP, "gosterge.sh")
        ad = "SIMARIK LA ISLA BONITA"
        bekle = ozet(b"".join(kare(ad[i:]) for i in range(len(ad) - 11)))
        ek(self.root(f"sh {GECICI}/gosterge.sh dene 'Şımarık La Isla Bonita'", 60)[:64] == bekle, "Betik bu cihazda dogru paket uretiyor")
        ek(bool(self.sh("pidof com.can.activity")), "CAN uygulamasi (com.can.activity) calisiyor")
        port = self.root(f"sh {GECICI}/gosterge.sh port"); ok = bool(re.fullmatch(r"/dev/tty\w+", port))
        ek(ok, "CAN kutusunun portu", port if ok else "tek bir port bulunamadi")
        pr = self.root(f"sh {GECICI}/gosterge.sh protokol"); pr = pr if re.fullmatch(r"\w+", pr) else ""
        ek(not pr or pr in PROTOKOLLER, "CAN protokolu", pr or "gunlukte gorunmuyor, ekran denemesi karar verecek")
        cag = self.root(f"cat {KANCA_CAGIRAN}")
        ek(KANCA in cag, "Ureticinin acilis kancasi", "" if KANCA in cag else "bu cihazda yok, kalici kurulamaz")
        m = [x.split() for x in self.sh("cat /proc/mounts").splitlines()]
        ek(any(len(x) > 3 and x[1] == "/jancar" and "rw" in x[3].split(",") for x in m), "/jancar yazilabilir")
        arm = "armeabi-v7a" in self.sh("getprop ro.product.cpu.abilist")
        aa = "projection.sink" in self.sh("pm list packages com.google.android.projection.sink")
        return s, {"port": port if ok else None, "arm": arm, "aa": aa}
    def goster(self, s, b):
        print("Cihaz:", self.sh("getprop ro.product.model"), "/", self.sh("getprop ro.build.display.id"), "/ Android", self.sh("getprop ro.build.version.release"))
        for ok, ad, n in s: print(("  [+] " if ok else "  [-] ") + ad + (f": {n}" if n else ""))
        if b:
            print("  [i] Yardimci program:", "uyumlu" if b["arm"] else "bu islemcide calismaz: hiz limiti ve diger uygulamalarin sarki adi olmaz")
            print("  [i] Android Auto alicisi:", "var" if b["aa"] else "taninmadi, Android Auto sarki adi gelmez")
        return all(x[0] for x in s)

    # --- acilis kancasi ---
    def kanca_oku(self):
        """(mevcut, asil): asil = ureticinin bizsiz icerigi, dosya yoksa None."""
        if not self.var(KANCA): return None, None
        x = self.oku(KANCA)
        if x is None: dur(f"{KANCA} okunamadi. Dokunulmadi.")
        asil = ESKI_BLOK.sub(b"", x.replace(BLOK, b""))
        for y in (YEDEK, ESKI["yedek"]):
            z = self.oku(y) if self.var(y) else None
            if z is not None and z.rstrip() == asil.rstrip(): asil = z; break
        return x, asil
    def kanca_yaz(self, x):
        """Sozdizimini sinar, sahip/izinleri korur, tek hamlede degistirir, diskten dogrular."""
        izin = self.root(f"stat -c '%u:%g %a' {KANCA}").split()
        if len(izin) != 2 or not re.fullmatch(r"\d+:\d+", izin[0]) or not re.fullmatch(r"[0-7]{3,4}", izin[1]): izin = ["0:1000", "644"]
        self.gonder(x, "kanca")
        if self.root(f"sh -n {GECICI}/kanca && echo TEMIZ") != "TEMIZ": return False
        self.root(f"cp {GECICI}/kanca {KANCA}.yeni"); self.root(f"chown {izin[0]} {KANCA}.yeni"); self.root(f"chmod {izin[1]} {KANCA}.yeni")
        if not self.ayni(f"{KANCA}.yeni", ozet(x)): self.root(f"rm -f {KANCA}.yeni"); return False
        self.root(f"mv {KANCA}.yeni {KANCA}"); self.diske_yaz()
        return self.ayni(KANCA, ozet(x))
    def kanca_geri(self, asil):
        if asil in (None, DEVAM): self.root(f"rm -f {KANCA}"); return not self.var(KANCA)
        return self.kanca_yaz(asil)
    def eskiyi_sil(self): self.root(f"rm -rf {ESKI['betik']} {ESKI['hiz']} {ESKI['hiz']}.dat {ESKI['hiz']}.kapali {ESKI['koruma']} {ESKI['koruma']}.neden {ESKI['yedek']} {ESKI['R']}")

    def ekran_denemesi(self, port, metin="TEST 123", sn=8):
        print(f"{sn} saniye boyunca '{metin}' gonderiliyor, arac ekranina bak...")
        return "GONDERILDI" in self.root(f"sh {GECICI}/gosterge.sh yaz {port} '{metin}' {sn}", 60)


def harita_indir():
    """Hollanda haritasini telefona indirir ve dogrular (yalniz teypte hic yoksa gerekir)."""
    try:
        with urllib.request.urlopen(f"{DEPO}/latest/download/surum.json", timeout=30) as r: b = json.load(r)
        with urllib.request.urlopen(f"{DEPO}/latest/download/hiz.dat.gz", timeout=60) as r: g = r.read(100_000_000)
        x = gzip.decompress(g)
    except (OSError, ValueError, EOFError) as e: print("Harita indirilemedi:", e); return None
    return x if ozet(g) == b["gz_sha256"] and ozet(x) == b["sha256"] else None


def kur(T):
    try: dk = float(T.sh("cat /proc/uptime").split()[0]) / 60
    except (ValueError, IndexError): dk = 0
    if dk < 10: dur(f"Teyp {dk:.0f} dakikadir acik. Yeniden baslama sorunu olmadigini gormek icin 10 dakika bekle.")
    s, b = T.incele()
    if not T.goster(s, b): dur("Bu cihaz desteklenmiyor. Hicbir sey kurulmadi.")
    if T.var("/system/etc/init/zafira_oto.rc"): dur("/system icinde eski servis duruyor; cift calisma olmasin diye durdum.")
    mevcut, asil = T.kanca_oku()
    if asil is not None and (re.search(rb"ZAFIRA|GOSTERGE", asil) or re.search(rb"^\s*(exit|exec|return)\b", asil, re.M)): dur(f"{KANCA} icerigi beklenmedik. Dokunulmadi.")

    # yardimci program islemciye, hiz limiti ayrica haritaya baglidir
    prog, hiz, harita = b["arm"], b["arm"], None
    program, guncelleyici = parca("prog"), lzma.decompress(parca("guncelle.xz"))
    if prog: T.gonder(program, "prog"); T.root(f"chmod 700 {GECICI}/prog")
    eldeki = T.root(f"{GECICI}/prog bilgi {HARITA}") if hiz and T.var(HARITA) else ""
    if not re.fullmatch(r"20\d{6}", eldeki): eldeki = ""
    if eldeki: print(f"Hiz haritasi teypte zaten var ({eldeki}).")
    elif hiz:
        print("Hollanda haritasi telefona indiriliyor (yaklasik 30 MB)..."); harita = harita_indir()
        if harita is None and not evet("Harita su an yok. Simdi haritasiz kurulsun mu? Teyp internet gorunce kendisi indirir"): dur("Vazgecildi.")
    if prog:
        T.gonder("package=a.b\nactive=true\nstate=PlaybackState {state=3, x}\nmetadata:size=3, description=Deneme, X, null\n", "ms")
        if T.root(f"sh -c '{GECICI}/prog medya-oku < {GECICI}/ms'") != "Deneme": dur("Yardimci program bu cihazda calismadi. Hicbir sey kurulmadi.")
    if hiz:
        if harita: print("Harita aktariliyor (51 MB), birkac dakika surebilir..."); T.gonder(harita, "hiz.dat", 900)
        dat = f"{GECICI}/hiz.dat" if harita else HARITA if eldeki else None
        # bilinen bir yol (Hollanda'da otoyol) bulunabilmeli
        if dat and not T.sh(f"echo 53.129334 6.609475 0 0 1798110000 | {T.kok}{GECICI}/prog sina {dat} {ULKELER}").startswith("1 "): dur("Hiz haritasi bu cihazda okunamadi. Hicbir sey kurulmadi.")
        if T.root(f"{GECICI}/prog ulke 41.01 28.97") != "TR": dur("Ulke tablosu bu cihazda okunamadi. Hicbir sey kurulmadi.")
        harita_ozeti = ozet(harita) if harita else T.ozeti(HARITA) if eldeki else ""
        print("Harita guncelleyici aktariliyor...")
        T.gonder(guncelleyici, "guncelle", 200); T.root(f"chmod 700 {GECICI}/guncelle")
        if "https olmali" not in T.root(f"{GECICI}/guncelle http://1.2.3.4 {HARITA}"): dur("Harita guncelleyici bu cihazda calismadi. Hicbir sey kurulmadi.")
    # kurulu surum guncelleniyorsa ekran zaten kanitli
    guncelleme = mevcut is not None and mevcut != asil and (T.var(BETIK) or T.var(ESKI["betik"]))
    print("\nGuncelleme: arac parkta, kontak acik olmali." if guncelleme else "\nSira ekran denemesinde: arac parkta, kontak acik olmali.")
    if not evet("Devam edilsin mi?"): dur("Vazgecildi.")
    onceki = next((x for x in ((BETIK, R, "gosterge.sh"), (ESKI["betik"], ESKI["R"], "zafira_oto")) if T.pid(x[1], x[2])), None)
    if not T.durdur(): dur("Calisan eski betik durmadi. Kurulum yapilmadi.")
    if not guncelleme:
        T.ekran_denemesi(b["port"])
        if not evet("Arac ekraninda TEST 123 yazdi mi?"):
            if onceki: T.baslat(*onceki)
            dur("Bu aracta yazi ekrana ulasmiyor. Hicbir sey kurulmadi.")

    T.root(f"rm -f {KORUMA} {KORUMA}.neden")
    T.root(f"cp {GECICI}/gosterge.sh {BETIK}"); T.root(f"chown root:root {BETIK}"); T.root(f"chmod 700 {BETIK}")
    kontrol = [(BETIK, ozet(TEYP))]
    if prog:
        T.root(f"mv {GECICI}/prog {PROG}"); T.root(f"chown root:root {PROG}"); T.root(f"chmod 700 {PROG}"); kontrol.append((PROG, ozet(program)))
    if hiz:
        if harita: T.root(f"mv {GECICI}/hiz.dat {HARITA}", 200)
        if harita or eldeki: T.root(f"chown root:root {HARITA}"); T.root(f"chmod 600 {HARITA}"); kontrol.append((HARITA, harita_ozeti))
        T.root(f"mv {GECICI}/guncelle {GUNCELLE}"); T.root(f"chown root:root {GUNCELLE}"); T.root(f"chmod 700 {GUNCELLE}"); kontrol.append((GUNCELLE, ozet(guncelleyici)))
    if asil is not None:
        T.gonder(asil, "asil"); T.root(f"cp {GECICI}/asil {YEDEK}"); kontrol.append((YEDEK, ozet(asil)))
    T.diske_yaz()
    bozuk = [y for y, o in kontrol if not T.ayni(y, o)]
    if bozuk: T.root(f"rm -f {BETIK}"); dur("Diskten dogrulanamadi, geri alindi: " + ", ".join(bozuk))
    yeni = BLOK + DEVAM if asil in (None, DEVAM) else asil + (b"" if asil.endswith(b"\n") else b"\n") + BLOK
    if not T.kanca_yaz(yeni):
        T.root(f"rm -f {BETIK}")
        if not T.kanca_geri(mevcut): dur(f"DIKKAT: {KANCA} geri yuklenemedi. Yedek: {YEDEK}. Teybi yeniden baslatma.")
        dur("Acilis satiri eklenemedi, geri alindi.")
    T.eskiyi_sil()
    print("\nKurulum tamam, dosyalar diskten dogrulandi." + ("" if hiz else " (hiz limiti olmadan)"))
    print("Calisiyor. Artik telefona ve internete ihtiyac yok." if T.baslat() else "Su an baslamadi; durum komutuna bak.")


def kaldir(T):
    if not T.durdur(): dur("Calisan betik durmadi, kaldirilmadi.")
    mevcut, asil = T.kanca_oku()
    if mevcut is not None and mevcut != asil and not T.kanca_geri(asil): dur("Ureticinin acilis dosyasi eski haline getirilemedi. Komutu yeniden calistir.")
    T.root(f"rm -rf {BETIK} {PROG} {HARITA} {HARITA}.indir {HARITA}.yeni {KAPALI} {SON} {GUNCELLE} {GUNCEL} {ULKELER} {TELEGRAM} {TELEGRAM}.msg {KORUMA} {KORUMA}.neden {YEDEK} {R}"); T.eskiyi_sil()
    print("Kaldirildi. Ureticinin dosyasi eski halinde.")


def bos_yer(T):
    x = T.sh("df -k /data").splitlines()[-1:] or [""]; n = re.findall(r"\s(\d+)", x[0])
    return f"{int(n[2]) // 1024} MB" if len(n) > 2 else "-"
def ulke_satirlari(T):
    ad = sorted(set(re.findall(r"\b([A-Z]{2})\.(?:dat|guncel)\b", T.root(f"ls {ULKELER}")))) if T.var(ULKELER) else []
    for a in ad:
        y = f"{ULKELER}/{a}"; g = T.root(f"cat {y}.guncel").splitlines() if T.var(f"{y}.guncel") else []
        yield f"  {a}: " + (T.root(f"{PROG} bilgi {y}.dat") if T.var(f"{y}.dat") else "yok") + " / " + (g[-1] if g else "-")


def indir(T, kod):
    """Teypteki guncelleyiciyi hemen calistirir."""
    nl = kod == "NL"; y, d = (HARITA, GUNCEL) if nl else (f"{ULKELER}/{kod}.dat", f"{ULKELER}/{kod}.guncel")
    print(f"{kod}: bakiliyor; buyuk ulkeler teybin interneti ile uzun surebilir...")
    T.root(f"mkdir -p {ULKELER}")
    c = (T.root(f"{GUNCELLE} {DEPO}/{'latest/download' if nl else 'download/ulkeler'} {y} {'' if nl else kod}", 3600).splitlines() or ["cevap yok"])[-1]; print(f"{kod}: {c}")
    if c.startswith("guncel"): T.sh(f"{T.kok}sh -c 'date +%s > {d}; echo elle: {c.replace('>', '')} >> {d}'")


def telegram(T):
    """Bot anahtari yalniz teypte (root'a acik dosyada) durur; telefona, depoya ya da ekrana yazilmaz."""
    if not T.var(GUNCELLE) or "ayari yok" not in T.root(f"{GUNCELLE} park-dene /yok"): dur("Once kur (ya da guncelle) komutunu calistir.")
    print("""
1. Telegram'da @BotFather'i ac, /newbot yaz, bir ad ve sonu 'bot' ile biten bir kullanici adi ver.
2. Verdigi anahtari kopyala (123456789:AA... gibi) ve buraya yapistir. Yazarken gorunmez.
   Anahtari kimseye, sohbete ya da GitHub'a yazma.""")
    anahtar = getpass.getpass("Bot anahtari: ").strip()
    if not re.fullmatch(r"\d{5,15}:[A-Za-z0-9_-]{20,80}", anahtar): dur("Bu bir bot anahtarina benzemiyor.")
    def cagir(m, **k):
        try:
            with urllib.request.urlopen(urllib.request.Request(f"{TG_API}/bot{anahtar}/{m}", json.dumps(k).encode(), {"Content-Type": "application/json"}), timeout=40) as r: return json.load(r)["result"]
        except urllib.error.HTTPError as e: dur("Telegram anahtari kabul etmedi." if e.code in (401, 404) else f"Telegram hatasi: {e.code}")
        except (OSError, ValueError): dur("Telefondan Telegram'a ulasilamadi.")
    bot = cagir("getMe")["username"]; kod = str(secrets.randbelow(900000) + 100000)
    print(f"\n3. Telegram'da @{bot} botunu ac, BASLAT'a bas ve su kodu gonder: {kod}\n   Bekleniyor (en cok 3 dakika)...")
    son, sohbet, bitis = 0, None, time.time() + 180
    while sohbet is None and time.time() < bitis:
        for g in cagir("getUpdates", offset=son, timeout=20, allowed_updates=["message"]):
            son = g["update_id"] + 1; m = g.get("message", {})
            if m.get("text", "").strip() == kod and m["chat"]["type"] == "private": sohbet = m["chat"]["id"]
    if sohbet is None: dur("Kod gelmedi. Komutu yeniden calistir.")
    cagir("getUpdates", offset=son)
    x = f"{anahtar}\n{sohbet}\n" + TG_EK
    T.gonder(x, "tg"); T.root(f"rm -f {TELEGRAM}.msg"); T.root(f"mv {GECICI}/tg {TELEGRAM}"); T.root(f"chown root:root {TELEGRAM}"); T.root(f"chmod 600 {TELEGRAM}"); T.diske_yaz()
    if not T.ayni(TELEGRAM, ozet(x)): T.root(f"rm -f {TELEGRAM}"); dur("Ayar teybe yazilamadi.")
    c = T.root(f"{GUNCELLE} park-dene {TELEGRAM}", 60)
    print("\nHazir. Teypten Telegram'a deneme yazisi gitti." if c == "gonderildi" else f"\nAyar kaydedildi ama teyp simdi gonderemedi: {c}\nTeybin interneti olunca calisir; durum komutundan izle.")
    if T.var(KAPALI): print("NOT: hiz limiti kapali. Park konumu da ayni GPS programini kullanir; hiz-ac ile ac.")


def yenile():
    """Depodaki en yeni surumu alir. Yerelde degisiklik varsa git kendisi durur, hicbir sey ezilmez."""
    if not shutil.which("git") or not (KOK / ".git").exists(): dur("Bu klasor git deposu degil. README.md'deki git clone adimini uygula.")
    g = lambda *a: subprocess.run(["git", "-C", str(KOK), *a], stdin=subprocess.DEVNULL, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)
    p = g("pull", "--ff-only")
    if p.returncode: dur("Yeni surum alinamadi:\n" + p.stdout.strip())
    print("Surum:", g("log", "-1", "--format=%cd %s", "--date=short").stdout.strip())


def durum(T):
    p, x = T.pid(), (T.oku(KANCA) if T.var(KANCA) else b"") or b""
    c = ["GOSTERGE", "Calisiyor: " + (f"evet (pid {p})" if p else "HAYIR"),
         "Kalici: " + ("evet" if BLOK in x and T.var(BETIK) else "HAYIR"),
         "Hiz: " + ("kurulu degil" if not T.var(PROG) else "kapali" if T.var(KAPALI) else "acik"),
         "Koruma: " + (T.root(f"cat {KORUMA}.neden") if T.var(f"{KORUMA}.neden") else "elle baslatildi"),
         "Teyp: " + T.sh("uptime"),
         "Sarki: " + (T.root(f"cat {R}/ad") if T.var(f"{R}/ad") else "-"),
         "Durum (AA caliyor, kaynak): " + (T.root(f"cat {R}/durum") if T.var(f"{R}/durum") else "-"),
         "Diger uygulama: " + (T.root(f"cat {R}/medya") if T.var(f"{R}/medya") else "-"),
         "Limit (limit, not, asim, GPS hizin): " + (T.root(f"cat {R}/hiz") if T.var(f"{R}/hiz") else "-"),
         "Harita: " + (T.root(f"{PROG} bilgi {HARITA}") if T.var(HARITA) and T.var(PROG) else "-") + " / son kontrol: " + ((T.root(f"cat {GUNCEL}").splitlines() or ["-"])[-1] if T.var(GUNCEL) else "henuz yok"),
         "Ulke: " + (T.root(f"cat {R}/ulke") if T.var(f"{R}/ulke") else (T.root(f"cat {ULKELER}/son") + " (son bilinen)" if T.var(f"{ULKELER}/son") else "-")),
         *ulke_satirlari(T),
         "Park konumu: " + ("kapali" if not T.var(TELEGRAM) else "acik / son gonderim: " + (T.root(f"cat {R}/park") if T.var(f"{R}/park") else "bu acilista henuz yok")),
         "Teypte bos yer: " + bos_yer(T),
         "GPS isteyenler: " + (", ".join(sorted(set(re.findall(r"UpdateRecord\[gps ([\w.]+)", T.sh("dumpsys location"))))) or "yok")]
    if T.var(ESKI["betik"]): c.append("NOT: eski zafira surumu duruyor, kur komutu temizler.")
    print("\n".join(c))
    if shutil.which("termux-clipboard-set"): subprocess.run(["termux-clipboard-set"], input="\n".join(c).encode(), timeout=20); print("(panoya kopyalandi)")


KOMUTLAR = ["kontrol", "kur", "guncelle", "durum", "ulke", "harita", "telegram", "telegram-kapat", "test", "baslat", "durdur", "hiz-kapat", "hiz-ac", "kaldir"]
def main():
    a = sys.argv[1:]
    if a and a[0] not in KOMUTLAR: sys.exit(__doc__)
    if a: k = a[0]
    else:
        print("GOSTERGE\n" + "\n".join(f"  {i}. {x}" for i, x in enumerate(KOMUTLAR, 1)))
        n = sor("Numara: ")
        if not n.isdigit() or not 1 <= int(n) <= len(KOMUTLAR): sys.exit("Gecersiz secim.")
        k = KOMUTLAR[int(n) - 1]
    kodlar = []
    if k == "ulke":
        kodlar = [x.upper() for x in a[1:] if re.fullmatch(r"[A-Za-z]{2}", x)] or sor("Ulke kodlari (or. DE BE TR): ").upper().split()
        a = [k] + [x for x in a[1:] if not re.fullmatch(r"[A-Za-z]{2}", x)]
        if not kodlar or not all(re.fullmatch(r"[A-Z]{2}", x) for x in kodlar): dur("Iki harfli ulke kodu yaz: DE BE TR gibi.")
    if k == "guncelle": # yeni surum alindiktan sonra kurulumu yeni dosya yapar
        yenile(); os.execv(sys.executable, [sys.executable, str(KOK / "gosterge.py"), "kur", *a[1:]])
    T = Teyp(adres_al(a[1] if len(a) > 1 else "")); T.baglan()
    if k != "kontrol" and T.kok is None: dur("Yonetici (root) erisimi yok; bu cihazda kullanilamaz.")
    try:
        if k == "kontrol": print("\nUygun." if T.goster(*T.incele()) else "\nBu cihaz desteklenmiyor.", "Hicbir sey kurulmadi.")
        elif k == "kur": kur(T)
        elif k == "kaldir": kaldir(T)
        elif k == "durum": durum(T)
        elif k == "durdur": print("Durduruldu; sonraki acilista kendi baslar." if T.durdur() else "Durdurulamadi.")
        elif k in ("harita", "ulke"):
            if not T.var(GUNCELLE): dur("Once kur komutunu calistir.")
            for x in kodlar or ["NL"]: indir(T, x)
        elif k == "telegram": telegram(T)
        elif k == "telegram-kapat":
            T.root(f"rm -f {TELEGRAM} {TELEGRAM}.msg {R}/yer {R}/park"); T.diske_yaz()
            print("Kapatilamadi." if T.var(TELEGRAM) else "Kapatildi, ayar teypten silindi. Telegram'daki son konum mesajini kendin silebilirsin.")
        elif k == "test":
            s, b = T.incele()
            if not T.goster(s, b): dur("Cihaz uygun degil, yazi gonderilmedi.")
            calisiyordu = bool(T.pid())
            if not T.durdur(): dur("Calisan betik durmadi.")
            T.ekran_denemesi(b["port"])
            if calisiyordu: T.baslat()
        else:
            if not T.var(BETIK): dur("Once kur komutunu calistir.")
            if k == "hiz-kapat": T.root(f"touch {KAPALI}")
            if k == "hiz-ac": T.root(f"rm -f {KAPALI}")
            if not T.durdur(): dur("Calisan betik durmadi.")
            print("Calisiyor." if T.baslat() else "Baslamadi.")
    finally: T.temizle()


if __name__ == "__main__":
    try: main()
    except (KeyboardInterrupt, EOFError): sys.exit("\nIptal edildi.")
