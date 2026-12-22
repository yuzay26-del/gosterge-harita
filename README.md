# Hollanda hız limiti haritası

Rijkswaterstaat'ın resmi hız limiti verisinden (WKD, CC-0) küçük, çevrimdışı bir harita üretir.

- Ayın 6'sında ve 16'sında yeni resmi veri var mı diye bakılır. Yoksa hiçbir şey yapılmaz.
- Yeni harita sınanır, sonra **Releases** altında `hiz.dat.gz` ve `surum.json` olarak yayımlanır.
- Depoda kişisel bilgi, konum ya da cihaz bilgisi yoktur.

Elle üretmek: `python3 harita/uret.py` (Python 3 ve gcc gerekir)

Levha her zaman esastır; bu veri yanlış ya da eski olabilir.
