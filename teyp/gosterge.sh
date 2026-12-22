#!/system/bin/sh
# GOSTERGE - teypte yonetici olarak calisir. Gecici dosyalar bellekte (/dev) durur.
export LC_ALL=C
R=${ZR:-/dev/gosterge}
P=${ZP:-/data/local/gosterge_prog}
HARITA=${ZH:-/data/local/gosterge_hiz.dat}
SON=${ZN:-/data/local/gosterge_son}
AA=com.google.android.projection.sink
G=${ZG:-/data/local/gosterge_guncelle}
GUN=${ZW:-/data/local/gosterge_guncel}      # "son basarili kontrol zamani" + son sonuc
DEPO=${ZA:-https://github.com/yuzay26-del/gosterge-harita/releases}
UK=${ZU:-/data/local/gosterge_ulke}         # KOD.dat ulke haritalari, KOD.guncel son kontrol, son = son ulke
TG=${ZT:-/data/local/gosterge_telegram}     # varsa park konumu gonderilir: bot anahtari + sohbet
T=' !"#$%&'"'"'()*+,-./0123456789:;<=>?@ABCDEFGHIJKLMNOPQRSTUVWXYZ[\]^_`abcdefghijklmnopqrstuvwxyz{|}~'

temizle(){ # Turkce/aksanli yaziyi ekranin gosterebildigi duz buyuk harfe cevirir
 local s ad son n k c on o i x
 s=$(printf '%s' "$1" | sed 's/ı/I/g;s/İ/I/g;s/ğ/G/g;s/Ğ/G/g;s/ü/U/g;s/Ü/U/g;s/ş/S/g;s/Ş/S/g;s/ö/O/g;s/Ö/O/g;s/ç/C/g;s/Ç/C/g;s/é/E/g;s/É/E/g;s/è/E/g;s/ê/E/g;s/ë/E/g;s/á/A/g;s/à/A/g;s/â/A/g;s/ä/A/g;s/Ä/A/g;s/ã/A/g;s/å/A/g;s/í/I/g;s/î/I/g;s/ï/I/g;s/ó/O/g;s/ô/O/g;s/ø/O/g;s/ú/U/g;s/û/U/g;s/ñ/N/g;s/ß/SS/g;s/’/'"'"'/g')
 ad=; son=' '; n=0
 while [ -n "$s" ] && [ $n -lt 60 ]; do
  k=${s#?}; c=${s%"$k"}; s=$k
  case "$T" in *"$c"*) ;; *) continue;; esac
  [ "$c$son" = '  ' ] && continue
  on=${T%%"$c"*}; o=${#on}
  if [ $o -ge 65 ] && [ $o -le 90 ]; then i=$((o-32)); x=$T; while [ $i -gt 0 ]; do x=${x#?}; i=$((i-1)); done; c=${x%"${x#?}"}; fi
  ad=$ad$c; son=$c; n=$((n+1))
 done
 printf '%s' "${ad% }"
}
kare(){ # kare METIN DOSYA: FD 10 00 + 12 karakter + toplam
 local y z c on o top b j h l
 y=$1; top=16; b='\375\020\000'; j=0
 while [ $j -lt 12 ]; do
  if [ -n "$y" ]; then z=${y#?}; c=${y%"$z"}; y=$z; on=${T%%"$c"*}; o=$((32+${#on})); else o=32; fi
  top=$((top+o)); b="$b\\$((o/64))$((o/8%8))$((o%8))"; j=$((j+1))
 done
 h=$((top/256)); l=$((top%256))
 printf "$b\\$((h/64))$((h/8%8))$((h%8))\\$((l/64))$((l/8%8))$((l%8))" > "$2"
}
kareler(){ # kareler TEMIZ_AD KLASOR: kayan yazinin butun karelerini uretir, sayisini yazar
 local k n; rm -rf "$2"; mkdir -p "$2"; k=$1; n=0
 while :; do kare "$k" "$2/$n"; n=$((n+1)); [ ${#k} -gt 12 ] || break; k=${k#?}; done
 echo $n
}
yaz_dosya(){ printf '%s\n' "$2" > "$1.t" && mv "$1.t" "$1"; }

oku(){ # gunluk satirlari -> durum: "AA_caliyor kaynak" (kaynak 0 yok, 1 radyo, 2 teybin muzigi/videosu)
 local satir cal kaynak ad a_aa a_tp f f0 fy hn d0
 cal=0; kaynak=0; a_aa=$(cat ad_aa 2>/dev/null); a_tp=; f0=; hn=0; d0=
 while IFS= read -r satir; do
  case "$satir" in
   *AHU.MEDIA_PLAYBACK*)
    case "$satir" in
     *'Song: '*) ad=${satir#*Song: }; ad=${ad%%Album:*}; ad=${ad%%Artist:*}
      [ "$ad" = "$a_aa" ] || { a_aa=$ad; yaz_dosya ad_aa "$ad"; };;
     *'State: 2'*) cal=1; kaynak=0;;
     *'State: '*) cal=0;;
    esac;;
   *'onEventMedia: Jancar media RADIO, open is true'*) kaynak=1; cal=0;;
   *'onEventMedia: Jancar media RADIO, open is false'*) [ $kaynak != 1 ] || kaynak=0;;
   *'onEventMedia: Jancar media MUSIC, open is true'*|*'onEventMedia: Jancar media VIDEO, open is true'*) kaynak=2; cal=0;;
   *'onEventMedia: Jancar media MUSIC, open is false'*|*'onEventMedia: Jancar media VIDEO, open is false'*) [ $kaynak != 2 ] || kaynak=0;;
   *'setMediaInfo: type: RADIO'*)
    [ $cal = 1 ] || [ $kaynak = 2 ] || kaynak=1
    f=${satir#*freq: }; f=${f%% *}
    case "$f" in ''|*[!0-9.]*) ;; *) if [ "$f" != "$f0" ]; then f0=$f
     case "$satir" in *'band: FM'*) fy="${f}MHZ";; *) fy="${f%%.*}KHZ";; esac
     yaz_dosya frek "$fy"; fi;; esac;;
   *'media:0|music(source:1{'*|*'media:2|video(source:2{'*) # "...), Ad.mp3|Sanatci|1/1"
    ad=${satir#*'), '}; ad=${ad%%\|*}
    [ "$ad" = null ] && continue
    case "$ad" in *.[mM][pP][34]|*.[mM]4[aA]|*.[wW][aA][vV]|*.[oO][gG][gG]|*.[mM][kK][vV]|*.[fF][lL][aA][cC]) ad=${ad%.*};; esac
    [ "$ad" = "$a_tp" ] || { a_tp=$ad; yaz_dosya ad_tp "$(printf '%s' "$ad" | sed 's/_/ /g')"; };;
   *) continue;;
  esac
  hn=$((hn+1)); [ $hn -gt 300 ] || printf '%s\n' "$satir" >> ham
  [ "$cal $kaynak" = "$d0" ] || { d0="$cal $kaynak"; yaz_dosya durum "$d0"; }
 done
}
gunluk(){ # once tampondaki son bilgiler, sonra canli akis
 logcat -d -v brief AHU.MEDIA_PLAYBACK:V '*:S' 2>/dev/null | grep 'Song: ' | tail -n 1
 logcat -d -v brief JLOG:D '*:S' 2>/dev/null | grep -E 'onEventMedia: Jancar media|setMediaInfo: type: RADIO' | tail -n 6
 logcat -d -v brief canbus:D '*:S' 2>/dev/null | grep -E 'media:(0.music.source:1|2.video.source:2)' | grep -v ', null|' | tail -n 1
 logcat -T 1 -v brief AHU.MEDIA_PLAYBACK:V JLOG:D canbus:D '*:S' 2>/dev/null
}
guncelle(){ # GPS'in gosterdigi ulkenin haritasi yoksa internet gorulur gorulmez iner; varsa haftada bir bakilir
 local u son a y d k z s h ert ertu
 mkdir -p $UK; ert=0; ertu=; sleep ${ZI:-60}
 while [ -f calis ]; do
  son=; [ -f $UK/son ] && read -r son < $UK/son
  u=$son; [ -f ulke ] && read -r u < ulke # konum henuz yoksa son bilinen ulke
  case "$u" in [A-Z][A-Z]) ;; *) u=NL;; esac
  [ "$u" = "$son" ] || echo $u > $UK/son
  if [ $u = NL ]; then a=$DEPO/latest/download; y=$HARITA; d=$GUN; k=; else a=$DEPO/download/ulkeler; y=$UK/$u.dat; d=$UK/$u.guncel; k=$u; fi
  z=0; [ -f $y ] && [ -f $d ] && read -r z < $d; case "$z" in ''|*[!0-9]*) z=0;; esac
  s=$(date +%s); [ "$u" = "$ertu" ] || ert=0
  if [ $s -gt 1790000000 ] && [ $s -ge $ert ] && { [ $((s-z)) -ge 604800 ] || [ $s -lt $z ]; }; then
   h=$($G $a $y $k 2>&1 | tail -n 1)
   case "$h" in guncel*) z=$s;; internet*|indirilemedi*) ;; *) ert=$((s+3600)); ertu=$u;; esac
   printf '%s\n%s\n' "$z" "$(date '+%F %T') $h" > $d.t && mv $d.t $d
  fi
  if [ -f $y ]; then sleep ${ZJ:-600}; else sleep ${ZQ:-60}; fi # eksik harita icin internet daha sik yoklanir
 done
}
gonder(){ cat "$1" > $PORT 2>/dev/null; acik=1; }
goster(){ # yeni sarki/frekans en az 8 saniye ve bir tam gecis gorunur, sonra yolun hizi sabit kalir
 local acik br cal kaynak aa hz not hz0 lim tur kip ham0 ham1 n i bek tm mg y sure bitti fz km yan
 acik=0; aa=0; hz0=0; lim=0; tur=0; ham0=; n=0; i=0; bek=0; mg=; sure=0; bitti=0; yan=0
 while [ -f calis ]; do
  cal=0; kaynak=0; hz=0; not=; fz=0; tm=
  read -r cal kaynak < durum 2>/dev/null
  [ -f hiz ] && read -r hz not fz km br < hiz 2>/dev/null
  [ -f medya ] && IFS= read -r tm < medya 2>/dev/null
  case "$hz" in ''|*[!0-9]*) hz=0;; esac
  tur=$((tur+1))
  if [ $((tur%15)) = 1 ] || [ "$cal$aa" = 10 ]; then pidof $AA >/dev/null && aa=1 || aa=0; fi
  if [ $hz != 0 ] && [ "$hz$br" != "$hz0" ]; then # ilk limit sarkiyi bolmez, sonraki degisiklikler 5 saniye araya girer
   [ "$hz0" = 0 ] || lim=8
   hz0=$hz$br
   case "$hz$br" in 999*) kare ' LIMIT YOK' khiz;; *mph) kare "$(printf 'MAX %5smph' $hz)" khiz;; *) kare "$(printf 'MAX %4skm/h' $hz)" khiz;; esac
  fi
  if [ "$fz" = 1 ] && [ $hz != 0 ]; then # hiz asimi: her seyin onunde, yanip soner
   yan=$((1-yan)); if [ $yan = 1 ]; then gonder khiz; else gonder bos; fi
   lim=0; i=0; bek=4; sleep 0.5; continue
  fi
  yan=0
  # hangi ad? oncelik: Android Auto > radyo > teybin muzigi > diger uygulamalar
  kip=bos; ham1=
  if [ "$cal" = 1 ] && [ $aa = 1 ]; then kip=ad; [ -f ad_aa ] && IFS= read -r ham1 < ad_aa
  elif [ "$kaynak" = 1 ]; then kip=ad; [ -f frek ] && IFS= read -r ham1 < frek
  elif [ "$kaynak" = 2 ]; then kip=ad; [ -f ad_tp ] && IFS= read -r ham1 < ad_tp
  elif [ -n "$tm" ]; then kip=ad; ham1=$tm; fi
  # Android Auto calarken diger uygulamalari sormaya gerek yok
  y=0; [ "$cal$aa" = 11 ] && y=1; [ "$y" = "$mg" ] || { mg=$y; echo $y > mesgul; }
  if [ $kip = ad ] && [ "$ham1" != "$ham0" ]; then
   ham0=$ham1; n=0; i=0; bek=4; sure=0; bitti=0; lim=0; y=$(temizle "$ham1"); printf '%s\n' "$y" > ad
   [ -z "$y" ] || n=$(kareler "$y" k)
  fi
  [ $n != 0 ] || kip=bos # adi bilinmiyor
  if [ $kip = bos ] || [ $bitti = 1 ]; then
   if [ $hz != 0 ]; then lim=0; gonder khiz; sleep 2; continue; fi
   if [ $kip = bos ]; then [ $acik = 0 ] || { gonder bos; acik=0; }; sleep 1; continue; fi
  elif [ $lim -gt 0 ]; then lim=$((lim-1)); gonder khiz; i=0; bek=4; sleep 0.6; continue; fi
  gonder k/$i
  if [ $n -gt 1 ]; then
   sure=$((sure+6)); sleep 0.6
   if [ $bek -gt 0 ]; then bek=$((bek-1))
   elif [ $((i+1)) -lt $n ]; then i=$((i+1)); [ $((i+1)) -lt $n ] || bek=3
   else i=0; bek=4; [ $sure -lt 80 ] || bitti=1; fi
  else sure=$((sure+15)); sleep 1.5; [ $sure -lt 80 ] || bitti=1; fi
 done
}
ttyler(){ q=$(pidof $1); q=${q%% *}; [ -n "$q" ] && ls -l /proc/$q/fd 2>/dev/null | sed -n 's#.*-> \(/dev/tty[A-Za-z0-9]*\)$#\1#p' | sort -u; }
port_bul(){ # CAN uygulamasinin actigi, sistem servisinin acmadigi tek seri port; kesin degilse bos
 mcu=" $(ttyler com.jancar.services | tr '\n' ' ') "; pr=
 for x in $(ttyler com.can.activity); do
  case "$mcu" in *" $x "*) continue;; esac
  [ -z "$pr" ] || return 1
  pr=$x
 done
 [ -n "$pr" ] && echo "$pr"
}
protokol(){ logcat -d -v brief canbus:V '*:S' 2>/dev/null | sed -n 's/.*: \([A-Za-z0-9]*Protoco*[a-z]*\)\..*/\1/p' | sort | uniq -c | sort -rn | sed -n '1s/^ *[0-9]* //p'; }
protokol_uygun(){ # teyp baska araca takilir ya da CAN profili degisirse yazma
 pt=$(protokol); case "$pt" in ''|SpOpelProtocol) return 0;; esac
 echo "CAN protokolu $pt, desteklenmiyor" > ${ZK:-/data/local/gosterge_koruma}.neden; return 1; }
koruma(){ # 0: calisabilir. Cok sik yeniden baslama, eski saat ya da KAPALI dosyasi varsa 1
 K=${ZK:-/data/local/gosterge_koruma}
 [ ! -e "${ZS:-/sdcard/Download}/GOSTERGE_KAPALI" ] || { echo "elle kapatildi" > $K.neden; return 1; }
 n=0; while [ "$(date +%s)" -lt 1790000000 ]; do n=$((n+1)); [ $n -lt 60 ] || { echo "saat gecersiz" > $K.neden; return 1; }; sleep 2; done
 s1=0; s2=0; read -r s1 s2 < $K 2>/dev/null; su_an=$(date +%s)
 case "$s1$s2" in ''|*[!0-9]*) s1=0; s2=0;; esac
 if [ $((su_an-s1)) -ge 0 ] && [ $((su_an-s1)) -lt 900 ]; then echo "15 dakikada 3 acilis, bu acilista calismadi" > $K.neden; return 1; fi
 izin=1; ek=; if [ $((su_an-s2)) -ge 0 ] && [ $((su_an-s2)) -lt 600 ]; then izin=0; ek=", hiz bu acilista kapali (teyp 10 dakika icinde yeniden acildi)"; fi
 echo "${s2:-0} $su_an" > $K; echo "calisti$ek" > $K.neden; sync
}
case "$1" in
 port) port_bul;;
 protokol) protokol;;
 yaz) # yaz PORT METIN SANIYE: kurulumdan once ekran denemesi
  kare "$3" "$0.kare"; n=0; while [ $n -lt $(($4*2)) ]; do cat "$0.kare" > "$2"; n=$((n+1)); sleep 0.5; done; kare '' "$0.kare"; cat "$0.kare" > "$2"; rm -f "$0.kare"; echo GONDERILDI;;
 dene) # oz sinama
  R=$R.dene; rm -rf "$R"; mkdir -p "$R" && cd "$R" || exit 1
  a=$(kareler "$(temizle "$2")" k); j=0; while [ $j -lt $a ]; do cat k/$j; j=$((j+1)); done | sha256sum
  cd /; rm -rf "$R";;
 calis)
  trap '' HUP
  eski=$(cat "$R/pid" 2>/dev/null)
  case "$eski" in ''|*[!0-9]*) ;; *) case "$(cat /proc/$eski/cmdline 2>/dev/null)" in *gosterge.sh*) exit 0;; esac;; esac
  if [ "$2" != elle ]; then sleep ${ZB:-45}; koruma || exit 0
  else izin=1; echo "0 $(date +%s)" > ${ZK:-/data/local/gosterge_koruma}; sync; fi
  renice -n 10 -p $$ >/dev/null 2>&1
  [ ! -e ${HARITA%.dat}.kapali ] || izin=0
  protokol_uygun || exit 0
  PORT=; n=0
  while [ -z "$PORT" ]; do PORT=$(port_bul); [ -n "$PORT" ] || { n=$((n+1)); [ $n -lt 150 ] || exit 1; sleep 2; }; done
  rm -rf "$R"; mkdir -p "$R" && cd "$R" || exit 1
  echo $$ > pid; : > calis; : > ham; echo '0 0' > durum; kare '' bos
  # az once durdurulduysa calan sarkinin adini hatirla
  if [ -f $SON ]; then { read -r z; IFS= read -r a; } < $SON; case "$z" in ''|*[!0-9]*) ;; *) z=$(($(date +%s)-z)); [ $z -lt 0 ] || [ $z -gt 180 ] || [ -z "$a" ] || printf '%s\n' "$a" > ad_aa;; esac; rm -f $SON; fi
  goster &
  if [ -x $P ]; then
   while [ -f calis ]; do $P medya medya mesgul 2>/dev/null; sleep 10; done &
   [ $izin = 1 ] && while [ -f calis ]; do $P calis $HARITA $UK hiz $G $TG 2>/dev/null; sleep 5; done &
   [ -x $G ] && guncelle &
  fi
  while [ -f calis ]; do gunluk | oku; sleep 2; done;;
 durdur)
  cd "$R" 2>/dev/null || exit 0
  [ ! -s ad_aa ] || { date +%s; cat ad_aa; } > $SON
  p=$(cat pid); rm -f calis; sleep 1.5
  case "$p" in ''|*[!0-9]*) exit 1;; esac
  case "$(cat /proc/$p/cmdline 2>/dev/null)" in *gosterge.sh*) kill -TERM -$p;; esac
  cd /; rm -rf "$R";;
esac
