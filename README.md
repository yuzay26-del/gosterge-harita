# Gösterge

Android teypten aracın üst ekranına (12 karakter) çalan şarkının adını ve bulunduğun yolun azami hızını yazar. Mevcut CAN kutusunu kullanır, ek donanım gerekmez. Kurulduktan sonra telefona ihtiyaç duymaz, teyp her açıldığında kendi başlar.

> **Limit bilgisi yardımcıdır.** Harita eksik ya da eski olabilir, geçici ve elektronik levhaları bilmez. Trafik levhası her zaman esastır. Teybe kurulum ve ayar yalnızca araç park halindeyken yapılmalıdır.

## Ekranda ne görünür?

| Ekran | Anlamı |
|---|---|
| Kayan yazı | Yeni şarkı ya da radyo frekansı. Bir kez okunacak kadar geçer. |
| `MAX   50km/h` | Bulunduğun yolun azami hızı. Sabit kalır. |
| Yanıp sönen limit | GPS hızın limiti 3 km/sa'ten fazla aştı. Limite inince durur. |
| `MAX   30mph` | Birleşik Krallık gibi mil kullanılan ülkeler |
| `LIMIT YOK` | Haritada "sınırsız" işaretli yol (Alman otobanı) |
| Limit yok, yalnız şarkı | Limit bilinmiyor, harita yok ya da GPS zayıf. Tahmini değer yazılmaz. |

Şarkı adı Android Auto'dan, teybin kendi oynatıcısından, radyodan ve diğer Android uygulamalarından alınır.

## Gerekenler

- **Teyp:** Android, yönetici (root) erişimi, açık ağ üzerinden ADB (5555), `com.can.activity` CAN uygulaması ve `/jancar/config/preinstall.sh` açılış kancası. Jancar/AutoAI 8227L üzerinde denendi.
- **CAN profili:** `SpOpelProtocol`. Başka profilde betik ekrana yazmaz.
- **Telefon:** [Termux](https://f-droid.org/packages/com.termux/). Bilgisayar gerekmez.

`kontrol` komutu teybin uygun olup olmadığını hiçbir şey değiştirmeden söyler.

## Kurulum

1. Teybi ve telefonu **aynı ağa** bağla. Telefonun hotspot'u da olur.
2. Teypte ağ üzerinden ADB'yi aç ve Wi-Fi ayrıntılarından IP adresini öğren.
3. Termux'ta bir kez şunları çalıştır:

   ```bash
   pkg update
   pkg install git python android-tools
   git clone https://github.com/yuzay26-del/gosterge-harita ~/gosterge
   cd ~/gosterge
   ```

4. Teybin uygunluğuna bak. IP'yi sorunca elle yaz, sonraki seferde Enter yeter:

   ```bash
   python3 gosterge.py kontrol
   ```

5. Araç parkta, kontak açık ve teyp **en az 10 dakikadır** açıkken kur:

   ```bash
   python3 gosterge.py kur
   ```

   Sorulara `EVET` yazarak ilerle. İlk kurulumda araç ekranında `TEST 123` görmen gerekir. Görmezsen `EVET` yazma, hiçbir şey kurulmaz.

6. Sonucu gör:

   ```bash
   python3 gosterge.py durum
   ```

İlk 30 dakika teybi izle. Sonra bir kez kontağı kapatıp aç, yaklaşık bir dakika içinde kendi başlamalı.

`gosterge3.py`, `gosterge4.py`, `gosterge5.py` ya da eski `zafira-*` sürümü kuruluysa kaldırman gerekmez, `kur` üzerine yeniler ve Hollanda haritasını yeniden indirmez.

## Güncelleme

Program ve teyp tek komutla güncellenir:

```bash
cd ~/gosterge
python3 gosterge.py guncelle
```

Bu komut yeni sürümü bu depodan alır (`git pull`) ve teybe kurar. Teyp, program kodunu kendi başına güncellemez. Bu bilinçli bir seçim: hatalı bir sürüm yoldayken teybi bozmasın.

**Haritalar** ise teypte kendiliğinden güncellenir, bir şey yapman gerekmez.

## Haritalar

- **Ülke:** GPS konumundan, teybin içindeki sınır tablosuyla internetsiz bulunur. Açılışta ve sürüş boyunca izlenir. Konumun GitHub'a gönderilmez. GitHub yalnızca hangi ülke dosyasının istendiğini görür.
- **Yeni ülke:** Haritası yoksa teyp dakikada bir interneti yoklar ve görür görmez indirir. İnternet kesilirse kaldığı yerden sürer.
- **Dönüş:** Eski ülkenin haritası silinmez. Yalnızca yer kalmazsa en eski ülke haritası silinir, Hollanda haritası hep kalır.
- **Yenileme:** Yalnızca bulunduğun ülkenin haritasına haftada bir bakılır, yeni sürüm varsa indirilir.
- **Hata:** Bozuk ya da yarım dosya reddedilir, eski harita çalışmaya devam eder.

**Yola çıkmadan önce** ülkeleri evde Wi-Fi ile indir, yoksa sınırda internet gelene kadar limit görünmez:

```bash
python3 gosterge.py ulke DE AT HU RS BG TR
```

**Kodlar ve ilk üretimdeki değerler** (Aralık 2026). "Limitli yol", limiti OpenStreetMap'te yazılı yolların oranıdır; ana yollarda genellikle daha yüksektir.

| Kod | Ülke | İndirme (MB) | Limitli yol |
|---|---|---|---|
| NL | Hollanda (resmi veri) | 29 | - |
| DE | Almanya | 81 | %65 |
| AD | Andorra | <1 | %43 |
| AL | Arnavutluk | 1 | %15 |
| AT | Avusturya | 11 | %52 |
| BY | Belarus | 4 | %34 |
| BE | Belçika | 10 | %57 |
| GB | Birleşik Krallık | 50 | %54 |
| BA | Bosna-Hersek | 1 | %9 |
| BG | Bulgaristan | 3 | %19 |
| CZ | Çekya | 8 | %38 |
| DK | Danimarka | 7 | %48 |
| EE | Estonya | 2 | %37 |
| FO | Faroe | <1 | %41 |
| FI | Finlandiya | 10 | %43 |
| FR | Fransa | 81 | %38 |
| GG | Guernsey Jersey | <1 | %75 |
| GE | Gürcistan | 1 | %10 |
| HR | Hırvatistan | 4 | %29 |
| IE | İrlanda | 9 | %50 |
| ES | İspanya | 26 | %21 |
| SE | İsveç | 22 | %67 |
| CH | İsviçre | 8 | %53 |
| IT | İtalya | 32 | %21 |
| IS | İzlanda | 1 | %71 |
| ME | Karadağ | <1 | %25 |
| XK | Kosova | <1 | %8 |
| MK | Kuzey Makedonya | <1 | %18 |
| CY | Kıbrıs | 1 | %19 |
| LV | Letonya | 2 | %32 |
| LI | Lihtenştayn | <1 | %80 |
| LT | Litvanya | 3 | %42 |
| LU | Lüksemburg | <1 | %85 |
| HU | Macaristan | 5 | %41 |
| MT | Malta | <1 | %31 |
| IM | Man Adası | <1 | %77 |
| MD | Moldova | <1 | %7 |
| MC | Monako | <1 | %43 |
| NO | Norveç | 14 | %50 |
| PL | Polonya | 19 | %40 |
| PT | Portekiz | 8 | %15 |
| RO | Romanya | 19 | %77 |
| SK | Slovakya | 3 | %38 |
| SI | Slovenya | 2 | %25 |
| RS | Sırbistan | 4 | %35 |
| TR | Türkiye | 9 | %4 |
| UA | Ukrayna | 8 | %14 |
| GR | Yunanistan | 8 | %17 |

Rusya dahil değildir. San Marino ve Vatikan İtalya, Cebelitarık İspanya haritasındadır.

### Verinin doğruluğu

| | Hollanda | Diğer ülkeler |
|---|---|---|
| Kaynak | Rijkswaterstaat WKD (resmi) | OpenStreetMap (gönüllü) |
| Gece/gündüz limiti | Var | Yok, temel limit görünür |
| Gidiş ve geliş farklı limit | Resmi veriye göre | Var |
| Eksik yol | Az | Ülkeye göre çok değişir |

## Park konumu (Telegram)

İsteğe bağlıdır, kurmazsan konum hiçbir yere gönderilmez. Açıkken araç her durduğunda konumu Telegram'daki **tek bir mesajda** sessizce güncellenir. Kontağı kapattığın yer son güncelleme olarak kalır.

```bash
python3 gosterge.py telegram
```

1. Telegram'da **@BotFather**'ı aç, `/newbot` yaz ve verdiği anahtarı kopyala.
2. Anahtarı Termux sorunca yapıştır (yazarken görünmez).
3. Kendi botunu aç, **Başlat**'a bas ve Termux'ta çıkan 6 haneli kodu gönder.
4. Teypten deneme yazısı gelince hazırdır.

Bilmen gerekenler:

- **Durduğun anda teybin interneti olmalı.** Mesaj gitmeden kontak ya da hotspot kapanırsa o konum kaybolur, Telegram'da bir önceki durak kalır. Mesajdaki güncelleme saatine bak.
- Kontak açıldıktan sonraki ilk 1-2 dakikada program henüz başlamamış olabilir. Çok kısa yolculuklar kaçabilir.
- Kapalı otoparkta GPS kaybolursa son sağlam konum, yani yaklaşık giriş gönderilir.
- Anahtar yalnızca teypte, yöneticinin okuyabildiği `/data/local/gosterge_telegram` dosyasında durur. Teybi satarsan önce `telegram-kapat` ya da `kaldir` çalıştır. Anahtar sızarsa @BotFather'da `/revoke` ile iptal et.
- Konum Telegram sunucularından geçer. Bot mesajları uçtan uca şifreli değildir.

## Komutlar

`python3 gosterge.py` yazarsan menü açılır. Doğrudan komut da verebilirsin. IP'yi en sona ekleyebilirsin: `python3 gosterge.py durum 192.168.1.50`

| Komut | Ne yapar |
|---|---|
| `kontrol` | Teyp uygun mu bakar, bir şey değiştirmez |
| `kur` | Kurar ya da kurulu olanı yeniler |
| `guncelle` | Yeni sürümü depodan alır ve kurar |
| `durum` | Çalışma, ülke, limit, haritalar, boş yer |
| `ulke DE BE` | Yazılan ülkelerin haritasını hemen indirir |
| `harita` | Hollanda haritasında yeni sürüm var mı bakar |
| `test` | 8 saniye `TEST 123` yazar |
| `durdur` / `baslat` | Geçici olarak durdurur / başlatır |
| `telegram` | Park konumunu Telegram'a bağlar |
| `telegram-kapat` | Park konumunu kapatır, ayarı teypten siler |
| `hiz-kapat` / `hiz-ac` | Hız limitini kapatır / açar (park konumu da onunla durur) |
| `kaldir` | Her şeyi siler, üreticinin açılış dosyasını eski haline getirir |

## Koruma

Teyp sık sık yeniden başlarsa program kendini geri çeker:

- 10 dakika içinde yeniden açılırsa o açılışta hız limiti ve park konumu kapalı kalır.
- 15 dakika içinde üçüncü açılışta hiç çalışmaz.
- Telefonsuz kapatmak için teybin `Download` klasörüne `GOSTERGE_KAPALI` adlı boş bir dosya koy ve teybi yeniden başlat. Dosyayı silince yeniden çalışır.

`/system` bölümüne dokunulmaz. Dosyalar `/data/local/gosterge*` altındadır. Üreticinin açılış dosyasına üç satır eklenir, aslı yedeklenir.

## Sorun giderme

| Belirti | Çözüm |
|---|---|
| `baglanilamadi` | IP değişmiş olabilir. Teyp ve telefon aynı ağda mı, ADB açık mı bak. Teyp ekranındaki izin penceresini onayla. |
| `Teyp ... dakikadir acik` | 10 dakika dolunca yeniden dene. |
| Limit görünmüyor | `durum` çıktısındaki nota bak: `gps-yok`/`gps-zayif` = açık havaya çık, `yol-yok` = harita yok ya da yol haritada değil, `limit-bilinmiyor` = yol var, limiti yazılmamış. |
| Şarkı görünmüyor | Şarkıyı değiştir, sonra `durum` çıktısına bak. |
| `internet yok` | Teybin interneti yok. Gelince kendisi indirir. |
| Park konumu gelmiyor | `durum` çıktısındaki `Park konumu` satırına bak. `internet yok` ise hotspot kapalıdır, `Telegram reddetti` ise `telegram` komutunu yeniden çalıştır. |
| `teypte yer yok` | Teypten dosya sil. Harita için boyutuna ek olarak 300 MB boş yer aranır. |
| `Yeni surum alinamadi` | Klasörde değişiklik yaptıysan yeniden kur: `rm -rf ~/gosterge` ve `git clone` adımı. Teypteki kurulum etkilenmez. |

## Kendi kendine çalışan kısım

| İş | Zaman | Sonuç |
|---|---|---|
| [Hollanda haritası](.github/workflows/harita.yml) | Ayın 6'sı ve 16'sı | Yeni resmi veri varsa yeni sürüm (`vYYYYMMDD`) |
| [Ülke haritaları](.github/workflows/ulkeler.yml) | Ayın 9'u, eksikler için 11'i ve 13'ü | [`ulkeler`](https://github.com/yuzay26-del/gosterge-harita/releases/tag/ulkeler) sürümündeki dosyalar |

Elle başlatmak için: **Actions** → iş → **Run workflow**.

## Klasörler

| Yol | İçerik |
|---|---|
| `gosterge.py` | Telefonda çalışan kurulum aracı |
| `teyp/` | Teybe kopyalananlar: ana betik ve derlenmiş iki yardımcı program |
| `harita/` | Harita üreticileri, GPS programı (`prog.c`), sınır tablosu |
| `kaynak/` | Harita indiricinin kaynağı ve `derle.sh` |

`prog.c` ya da indirici değişirse `sh kaynak/derle.sh` çalıştırıp `teyp/` klasörünü de gönder.

## Veri kaynakları ve lisansları

- Hollanda: Rijkswaterstaat, Wegkenmerkendatabase (WKD), CC-0.
- Diğer ülkeler: © [OpenStreetMap katkıcıları](https://www.openstreetmap.org/copyright), ODbL 1.0. Üretilen ülke haritaları da ODbL 1.0 altındadır. Dosyalar [Geofabrik](https://download.geofabrik.de) üzerinden alınır.
- Sınırlar: Natural Earth, kamu malı.
