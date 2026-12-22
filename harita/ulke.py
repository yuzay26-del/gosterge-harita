#!/usr/bin/env python3
"""Bir ulkenin OpenStreetMap yollarindan hiz haritasi uretir.   python3 ulke.py KOD [yerel.osm.pbf]
Cikti: cikti/KOD-TARIH.dat.gz ve cikti/KOD.json   Veri: (c) OpenStreetMap katkicilari, ODbL 1.0"""
import datetime, gzip, hashlib, json, os, shutil, subprocess, sys, time, urllib.request
ULKE = dict(x.split(":") for x in """AL:albania AD:andorra AT:austria BY:belarus BE:belgium BA:bosnia-herzegovina BG:bulgaria HR:croatia CY:cyprus
CZ:czech-republic DK:denmark EE:estonia FO:faroe-islands FI:finland FR:france GE:georgia DE:germany GR:greece GG:guernsey-jersey HU:hungary IS:iceland
IE:ireland-and-northern-ireland IM:isle-of-man IT:italy XK:kosovo LV:latvia LI:liechtenstein LT:lithuania LU:luxembourg MK:macedonia MT:malta MD:moldova
MC:monaco ME:montenegro NO:norway PL:poland PT:portugal RO:romania RS:serbia SK:slovakia SI:slovenia ES:spain SE:sweden CH:switzerland TR:turkey UA:ukraine
GB:united-kingdom""".split())
UA = {"User-Agent": "gosterge-harita (github.com/yuzay26-del/gosterge-harita)"}
def ac(u): return urllib.request.urlopen(urllib.request.Request(u, headers=UA), timeout=120)
def calis(*a, **k): subprocess.run(a, check=True, **k)
def main():
    if sys.argv[1] == "liste": print(json.dumps(sorted(ULKE))); return
    if sys.argv[1] == "eksik": # girdi: yayimdaki dosyalar ["DE-20261221", ...]
        sinir = (datetime.date.today() - datetime.timedelta(20)).strftime("%Y%m%d")
        taze = {x[:2] for x in json.load(sys.stdin) if x[3:] >= sinir}
        print(json.dumps(sorted(set(ULKE) - taze))); return
    kod = sys.argv[1]; pbf = "ham.osm.pbf"; os.makedirs("cikti", exist_ok=True)
    if len(sys.argv) > 2: shutil.copy(sys.argv[2], pbf)
    else:
        for d in range(12): # sunucu bazen baglantiyi reddeder ya da cok yavaslar: birak, kaldigi yerden yeniden baglan
            try:
                dizin = {f["properties"]["id"]: f["properties"]["urls"]["pbf"] for f in json.load(ac("https://download.geofabrik.de/index-v1-nogeom.json"))["features"]}
                r = subprocess.run(["curl", "-fsSL", "-A", UA["User-Agent"], "--connect-timeout", "30", "--speed-limit", "1500000", "--speed-time", "60", "-C", "-", "-o", pbf, dizin[ULKE[kod]]])
                print("indirme", d + 1, "sonuc", r.returncode, os.path.getsize(pbf) if os.path.exists(pbf) else 0, flush=True)
                if r.returncode == 0: break
            except OSError as e: print("indirme:", e, flush=True)
            time.sleep(min(30 * (d + 1), 120))
        else: sys.exit("indirilemedi")
    b = json.loads(subprocess.check_output(["osmium", "fileinfo", "-j", pbf])); z = b["header"]["option"].get("timestamp") or b["header"]["option"].get("osmosis_replication_timestamp")
    tarih = z[:10].replace("-", "") if z else time.strftime("%Y%m%d", time.gmtime())
    calis("gcc", "-O2", "-w", "opl.c", "-o", "opl", "-lm"); calis("gcc", "-O2", "-w", "prog.c", "-o", "prog", "-lm")
    sinif = ",".join("motorway,trunk,primary,secondary,tertiary,unclassified,residential,living_street,motorway_link,trunk_link,primary_link,secondary_link,tertiary_link,service".split(","))
    calis("osmium", "tags-filter", "-O", "-o", "yol.osm.pbf", pbf, "w/highway=" + sinif); os.remove(pbf)
    calis("osmium", "add-locations-to-ways", "-O", "-i", "sparse_file_array", "-o", "konumlu.osm.pbf", "yol.osm.pbf"); os.remove("yol.osm.pbf")
    dat = f"cikti/{kod}.dat"
    o = subprocess.Popen(["osmium", "cat", "-t", "way", "-f", "opl,locations_on_ways=true", "-o", "-", "konumlu.osm.pbf"], stdout=subprocess.PIPE)
    calis("./opl", kod, tarih, dat, stdin=o.stdout); o.stdout.close()
    if o.wait(): sys.exit("osmium hatasi")
    os.remove("konumlu.osm.pbf")
    if subprocess.check_output(["./prog", "bilgi", dat], text=True).strip() != tarih: sys.exit("harita okunamadi")
    oz = lambda y: hashlib.file_digest(open(y, "rb"), "sha256").hexdigest()
    gz = f"cikti/{kod}-{tarih}.dat.gz"
    with open(dat, "rb") as f, open(gz, "wb") as h, gzip.GzipFile("", "wb", 6, h, 0) as g: shutil.copyfileobj(f, g, 1 << 20)
    j = {"ulke": kod, "tarih": int(tarih), "boyut": os.path.getsize(dat), "sha256": oz(dat), "gz_boyut": os.path.getsize(gz), "gz_sha256": oz(gz), "dosya": os.path.basename(gz)}
    json.dump(j, open(f"cikti/{kod}.json", "w"), indent=1); os.remove(dat); print(j)
main()
