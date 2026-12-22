#!/usr/bin/env python3
"""En yeni resmi hiz limiti verisini bulur, kucuk haritayi uretir, sinar ve surum.json yazar.
Yeni veri yoksa hicbir sey uretmez. Kaynak: Rijkswaterstaat WKD (CC-0)."""
import datetime, gzip, hashlib, json, os, re, shutil, subprocess, sys, urllib.request, zipfile
from pathlib import Path
KOK = "https://downloads.rijkswaterstaatdata.nl/wkd/geogegevens/Geopackage/Maximum%20snelheden/"
B = Path(__file__).resolve().parent; DEPO = B.parent
def al(u): return urllib.request.urlopen(urllib.request.Request(u, headers={"User-Agent": "gosterge-harita"}), timeout=120)
def cikti(k, v):
    print(f"{k}={v}")
    if os.environ.get("GITHUB_OUTPUT"): open(os.environ["GITHUB_OUTPUT"], "a").write(f"{k}={v}\n")
def main():
    eski = json.loads((DEPO / "surum.json").read_text()) if (DEPO / "surum.json").exists() else {}
    tarih = max(datetime.date(int(y), int(a), int(g)) for g, a, y in re.findall(r'href="(\d\d)-(\d\d)-(\d{4})\.zip"', al(KOK).read().decode()))
    no = int(tarih.strftime("%Y%m%d"))
    if no <= eski.get("tarih", 0): cikti("yeni", "hayir"); return
    if tarih > datetime.date.today() + datetime.timedelta(days=40): sys.exit("tarih anlamsiz")
    os.chdir(B)
    with al(KOK + tarih.strftime("%d-%m-%Y") + ".zip") as r, open("w.zip", "wb") as f: shutil.copyfileobj(r, f, 1 << 20)
    with zipfile.ZipFile("w.zip") as z:
        ad = [n for n in z.namelist() if n.lower().endswith(".gpkg")]
        if len(ad) != 1: sys.exit(f"beklenmedik icerik: {z.namelist()}")
        with z.open(ad[0]) as r, open("w.gpkg", "wb") as f: shutil.copyfileobj(r, f, 1 << 20)
    subprocess.run([sys.executable, "dok.py", str(B / "w.gpkg")], check=True)
    subprocess.run("gcc -O2 -w yap.c -o yap -lm && gcc -O2 -w prog.c -o prog -lm", shell=True, check=True)
    subprocess.run(["./yap", str(no)], check=True)
    veri = Path("hiz.dat").read_bytes()
    # --- sinama: bozuk ya da eksik veri yayimlanmasin ---
    if subprocess.run(["./prog", "bilgi", "hiz.dat"], capture_output=True, text=True).stdout.strip() != str(no): sys.exit("harita gecersiz")
    if eski and not .85 < len(veri) / eski["boyut"] < 1.2: sys.exit("harita boyutu supheli")
    if not 35e6 < len(veri) < 90e6: sys.exit("harita boyutu sinir disi")
    import sqlite3, struct
    c = sqlite3.connect(f"file:{B}/w.gpkg?mode=ro", uri=True); dogru = top = 0; giris, bek = [], []
    for g, h in c.execute("select geom,MAXSHD from Snelheden where id%997=3 and MAXSHD in ('30','50','60','80') and BST_CODE='RB' and MAXSHD_ALT is null and NAAR-VAN>100"):
        k = struct.unpack_from("<I", g, 45)[0]; i = k // 2
        x, y = struct.unpack_from("<dd", g, 49 + 16 * i); giris.append(f"{x} {y}"); bek.append(int(h))
    r = subprocess.run(["./prog", "sina-rd", "hiz.dat", "/yok"], input="\n".join(giris), capture_output=True, text=True).stdout.split("\n")
    for a, h in zip(r, bek): top += 1; dogru += a.split()[1:2] == [str(h)]
    print(f"sinama: {dogru}/{top}")
    if top < 300 or dogru / top < .93: sys.exit("sinama tutmadi")
    with open("hiz.dat.gz", "wb") as f, gzip.GzipFile("", "wb", 9, f, 0) as z: z.write(veri)
    gz = Path("hiz.dat.gz").read_bytes()
    (DEPO / "surum.json").write_text(json.dumps({"tarih": no, "boyut": len(veri), "sha256": hashlib.sha256(veri).hexdigest(), "gz_boyut": len(gz), "gz_sha256": hashlib.sha256(gz).hexdigest()}, indent=1) + "\n")
    cikti("yeni", "evet"); cikti("tarih", no)
if __name__ == "__main__": main()
