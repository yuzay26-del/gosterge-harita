/* ZFH2: OpenStreetMap'ten uretilen ulke haritasi. 1000 m hucre; her satirin boylam olcegi kendi enlemine gore.
   hiz kodu: 0 bilinmiyor, 1-160 km/sa, 161-254 mil/sa (kod-160), 255 sinir yok. v: cizim yonu, alt: ters yon */
#define H2 1000.
#define ENM 111320.
typedef struct { char im[4]; uint32_t tarih,nx,ny; int32_t j0,lo0e7; char kod[4]; uint32_t bos; } Baslik2;
static double kx2(int j){ return ENM*cos((j+.5)*H2/ENM/57.29577951308232); }
static double kmsaat(int k){ return k==255?999:k>160?(k-160)*1.609344:k; }
