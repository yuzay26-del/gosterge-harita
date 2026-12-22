/* Teypte calisir: GPS konumunu okur, en yakin yolun azami hizini yazar. Konumu kaydetmez, gondermez. */
#include "ortak.h"
#include <unistd.h>
#include <fcntl.h>
#include <time.h>
#include <signal.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <poll.h>
#include <dirent.h>
#include "ortak2.h"
#include "ulke.h"
typedef struct { int tip; uint32_t tarih,nx,ny,n; int j0; double lo0; char kod[4]; ino_t ino; const uint32_t*ix; const Kayit*rec; } Harita;
#define ENCOK 60
static Harita hr[ENCOK]; static int hn;
static int harita(const char*y){ int f=open(y,O_RDONLY); struct stat s; if(f<0)return 0; if(hn>=ENCOK||fstat(f,&s)||s.st_size<32){close(f);return 0;}
 const char*m=mmap(0,s.st_size,PROT_READ,MAP_SHARED,f,0); close(f); if(m==MAP_FAILED)return 0;
 Harita h={0}; const Baslik*b=(const void*)m; size_t bas; h.nx=b->nx; h.ny=b->ny; h.tarih=b->tarih; h.ino=s.st_ino;
 if(!memcmp(b->im,"ZFH1",4)&&h.nx==NX&&h.ny==NY){ h.tip=1; bas=sizeof*b; strcpy(h.kod,"NL"); }
 else if(!memcmp(b->im,"ZFH2",4)&&h.nx&&h.ny&&h.nx<20000&&h.ny<20000){ const Baslik2*c=(const void*)m; h.tip=2; bas=sizeof*c; h.j0=c->j0; h.lo0=c->lo0e7/1e7; memcpy(h.kod,c->kod,3); }
 else goto kotu;
 { uint64_t N=(uint64_t)h.nx*h.ny; if((uint64_t)s.st_size<bas+4*(N+1))goto kotu; h.ix=(const void*)(m+bas); h.rec=(const void*)(h.ix+N+1); h.n=h.ix[N];
 for(uint64_t i=0;i<N;i++)if(h.ix[i+1]<h.ix[i])goto kotu;
 if((uint64_t)s.st_size!=bas+4*(N+1)+(uint64_t)h.n*sizeof(Kayit))goto kotu; }
 madvise((void*)m,s.st_size,MADV_RANDOM); hr[hn++]=h; return 1;
 kotu: munmap((void*)m,s.st_size); return 0; }
static int dat(const char*a){ return strlen(a)==6&&!strcmp(a+2,".dat"); }
static void haritalar(const char*nl,const char*kl){ harita(nl); DIR*d=opendir(kl); struct dirent*e; if(!d)return;
 while((e=readdir(d)))if(dat(e->d_name)){ char y[512]; snprintf(y,sizeof y,"%s/%s",kl,e->d_name); harita(y); } closedir(d); }
/* dosyalar degisti mi: adlarin ve inode'larin toplami */
static uint64_t imza(const char*nl,const char*kl){ struct stat z; uint64_t t=stat(nl,&z)?0:z.st_ino*31+7; DIR*d=opendir(kl); struct dirent*e; if(!d)return t;
 while((e=readdir(d)))if(dat(e->d_name)){ char y[512]; snprintf(y,sizeof y,"%s/%s",kl,e->d_name); if(!stat(y,&z))t+=(z.st_ino*31+7)*(e->d_name[0]*256+e->d_name[1]); } closedir(d); return t; }
static const char*ulke(double la,double lo){ int i=(int)floor((lo+25)/UD),j=(int)floor((la-34)/UD); if(i<0||j<0||i>=UNX||j>=UNY)return "";
 int k=0; for(uint32_t q=uix[j];q<uix[j+1]&&(int)(uv[q]>>6)<=i;q++)k=uv[q]&63; return ukod[k]; }
static void rd(double la,double lo,double*x,double*y){ double p=.36*(la-52.15517440),l=.36*(lo-5.38720621);
 *x=155000+190094.945*l-11832.228*p*l-114.221*p*p*l-32.391*l*l*l-.705*p-2.340*p*p*p*l-.608*p*l*l*l-.008*l*l+.148*p*p*l*l*l;
 *y=463000+309056.544*p+3638.893*l*l+73.077*p*p-157.984*p*l*l+59.788*p*p*p+.433*l-6.439*p*p*l*l-.032*p*l+.092*l*l*l*l-.054*p*l*l*l*l; }
static int nl_saat(time_t t){ struct tm g; gmtime_r(&t,&g); int yz=0,ay=g.tm_mon;
 if(ay>2&&ay<9)yz=1; else if(ay==2||ay==9){ int pz=g.tm_mday-g.tm_wday, son=pz+((31-pz)/7)*7; int sonra=g.tm_mday>son||(g.tm_mday==son&&g.tm_hour>=1); yz=ay==2?sonra:!sonra; }
 return (g.tm_hour+1+yz)%24; }
typedef struct { int var; int yol,hiz; double uz; } Sonuc;
static Sonuc tara(const Harita*H,uint32_t h,double px,double py,double kmh,double yon,int saat,int onceki,int no){ Sonuc e={0,-1,0,1e9}; double en=1e9;
 for(uint32_t k=H->ix[h];k<H->ix[h+1];k++){ const Kayit*r=H->rec+k; double dx=r->x2-r->x1,dy=r->y2-r->y1,L=dx*dx+dy*dy;
  double t=L>0?((px-r->x1)*dx+(py-r->y1)*dy)/L:0; t=t<0?0:t>1?1:t; double d=hypot(px-r->x1-t*dx,py-r->y1-t*dy)/10;
  if(d>30)continue; double m=d; int hz,yol=no<<16|r->yol,ters=0;
  if(kmh>8&&L>0){ double a=fabs(fmod(fmod(atan2(dx,dy)*57.29577951-yon,360)+360,360)); if(a>180)a=360-a; ters=a>90; if(ters)a=180-a; if(a>50)m+=40; else m+=a*.35; }
  if(H->tip==1)hz=(r->alt&&(saat<6||saat>=19)?r->alt:r->v)*5; else hz=ters?r->alt:r->v;
  double g=kmsaat(hz); if(hz&&kmh>g+30)m+=8; if(hz&&g>=100&&kmh>8&&kmh<45)m+=4; if(yol==onceki)m-=4;
  if(m<en){en=m;e=(Sonuc){1,yol,hz,d};} }
 if(en>32)e.var=0; return e; }
/* once Hollanda'nin resmi haritasi, orada yol yoksa ulke haritalari; limiti bilinen sonuc onceliklidir */
static Sonuc bul(double la,double lo,double kmh,double yon,int saat,int onceki){ Sonuc e={0,-1,0,1e9};
 for(int tip=1;tip<3;tip++)for(int q=0;q<hn;q++){ const Harita*H=hr+q; if(H->tip!=tip)continue; Sonuc r; int i,j; double px,py;
  if(tip==1){ double x,y; rd(la,lo,&x,&y); i=(int)floor((x-X0)/HUCRE); j=(int)floor((y-Y0)/HUCRE); px=(x-X0-i*(double)HUCRE)*10; py=(y-Y0-j*(double)HUCRE)*10; }
  else { double y=la*ENM; int J=(int)floor(y/H2); double x=(lo-H->lo0)*kx2(J); i=(int)floor(x/H2); j=J-H->j0; px=(x-i*H2)*10; py=(y-J*H2)*10; }
  if(i<0||j<0||i>=(int)H->nx||j>=(int)H->ny)continue;
  r=tara(H,(uint32_t)j*H->nx+i,px,py,kmh,yon,saat,onceki,q);
  if(r.var&&(!e.var||(!e.hiz&&r.hiz)))e=r; if(e.var&&(e.hiz||tip==1))return e; }
 return e; }
/* dumpsys ciktisindan en yeni gps konumu */
typedef struct { double la,lo,hAcc,et,vel,bear; } Konum;
static int coz(const char*s,Konum*k){ int v=0; k->et=-1;
 while((s=strstr(s,"Location[gps "))){ s+=13; double a[4]; char b[96]; int n=0; while(s[n]&&s[n]!=' '&&n<95){b[n]=s[n];n++;} b[n]=0;
  Konum q={0,0,999,-1,0,0}; if(strchr(b,'.')){ if(sscanf(b,"%lf,%lf",&q.la,&q.lo)!=2)continue; }
  else { char c[2]; if(sscanf(b,"%lf%1[,]%lf%1[,]%lf%1[,]%lf",a,c,a+1,c,a+2,c,a+3)!=7)continue; char z[128],*p1=strchr(b,','),*p2=strchr(p1+1,','); *p1='.';*p2=' ';*strchr(p2+1,',')='.'; snprintf(z,sizeof z,"%s",b); if(sscanf(z,"%lf %lf",&q.la,&q.lo)!=2)continue; }
  const char*son=strchr(s,'\n'); if(!son)son=s+strlen(s); char st[512]; int m=son-s; if(m>511)m=511; memcpy(st,s,m); st[m]=0; char*p;
  if((p=strstr(st,"hAcc=")))q.hAcc=atof(p+5); if((p=strstr(st,"vel=")))q.vel=atof(p+4); if((p=strstr(st,"bear=")))q.bear=atof(p+5);
  if((p=strstr(st,"et="))){ p+=3; if(*p=='+')p++; double T=0; while(*p>='0'&&*p<='9'){ char*z; long u=strtol(p,&z,10); if(z[0]=='m'&&z[1]=='s'){T+=u/1000.;p=z+2;} else if(*z=='d'){T+=u*86400.;p=z+1;} else if(*z=='h'){T+=u*3600.;p=z+1;} else if(*z=='m'){T+=u*60.;p=z+1;} else if(*z=='s'){T+=u;p=z+1;} else break; } q.et=T; }
  if(q.et>k->et){*k=q;v=1;} }
 return v; }
static char tampon[1<<18];
static int dumpsys(const char*servis){ int p[2]; if(pipe(p))return 0; pid_t c=fork(); if(c<0){close(p[0]);close(p[1]);return 0;}
 if(!c){ dup2(p[1],1); int n=open("/dev/null",O_RDWR); dup2(n,0); dup2(n,2); close(p[0]); close(p[1]); const char*d=getenv("ZDUMP"); if(!d)d="/system/bin/dumpsys"; execl(d,"dumpsys",servis,(char*)0); _exit(127); }
 close(p[1]); int n=0; struct pollfd f={p[0],POLLIN,0}; time_t t0=time(0);
 while(n<(int)sizeof tampon-1&&time(0)-t0<8){ int q=poll(&f,1,3000); if(q<=0)break; int k=read(p[0],tampon+n,sizeof tampon-1-n); if(k<=0)break; n+=k; }
 tampon[n]=0; close(p[0]); kill(c,SIGKILL); waitpid(c,0,0); return n; }
static double acik(void){ struct timespec t; clock_gettime(CLOCK_BOOTTIME,&t); return t.tv_sec+t.tv_nsec/1e9; }
static long bellek(void){ FILE*f=fopen("/proc/meminfo","r"); char s[128]; long k=-1; if(!f)return -1; while(fgets(s,128,f))if(sscanf(s,"MemAvailable: %ld",&k)==1)break; fclose(f); return k; }
static void yaz(const char*d,int k,const char*not,int fazla,int km){ char g[256]; snprintf(g,sizeof g,"%s.t",d); FILE*f=fopen(g,"w"); if(!f)return;
 fprintf(f,"%d %s %d %d %s\n",k==255?999:k>160?k-160:k,not,fazla,km,k>160&&k<255?"mph":"km/h"); fclose(f); rename(g,d); }
static void yazu(const char*k){ FILE*f=fopen("ulke.t","w"); if(!f)return; fprintf(f,"%s\n",k); fclose(f); rename("ulke.t","ulke"); }
/* Calan (state=3) ve etkin medya oturumunun basligi: "metadata:size=N, description=Baslik, Sanatci, Album" */
static int medya_bul(char*s,char*o,int n){ char pk[128]=""; int et=0,st=0; o[0]=0;
 for(char*l=strtok(s,"\n");l;l=strtok(0,"\n")){ while(*l==' ')l++; char*p;
  if(!strncmp(l,"package=",8)){snprintf(pk,sizeof pk,"%s",l+8);et=st=0;}
  else if(!strncmp(l,"active=",7))et=!strncmp(l+7,"true",4);
  else if((p=strstr(l,"PlaybackState {state=")))st=atoi(p+21);
  else if(!strncmp(l,"metadata:",9)&&(p=strstr(l,"description="))){ p+=12;
   if(et&&st==3&&strcmp(p,"null")&&strncmp(p,"null, ",6)&&strcmp(pk,"com.jancar.services")&&strcmp(pk,"com.google.android.projection.sink")){
    for(int i=0;i<2;i++){ char*q=0,*r=p; while((r=strstr(r,", "))){q=r;r+=2;} if(q)*q=0; }
    if(*p){snprintf(o,n,"%s",p);return 1;} } } }
 return 0; }
static int medya(const char*d,const char*mesgul){ char o[512],e[512]="\1",g[256]; snprintf(g,sizeof g,"%s.t",d);
 for(;;){ if(getppid()==1)return 0; int k='0'; FILE*m=fopen(mesgul,"r"); if(m){k=fgetc(m);fclose(m);} int bek=3; o[0]=0;
  if(k!='1'){ double b=acik(); int n=dumpsys("media_session"); if(acik()-b>1.5)bek=20; if(n)medya_bul(tampon,o,sizeof o); }
  if(strcmp(o,e)){ FILE*f=fopen(g,"w"); if(f){fprintf(f,"%s\n",o);fclose(f);rename(g,d);strcpy(e,o);} } sleep(bek); } }
/* Park konumu. Kontak kapaninca elektrik ve hotspot birlikte gider; "park etti" diye beklenmez, arac durur durmaz yer
   yazilir ve gonderici ayri surecte baslar. Kapali otoparkta GPS kaybolursa son saglam konum kullanilir.
   Yer dosyasi yalniz bellektedir (/dev), gidince silinir. */
static double mesafe(double a,double b,double c,double d){ return hypot((c-a)*ENM,(d-b)*ENM*cos(a/57.29577951)); }
static struct { const char*g,*ayar; double la,lo,da,yla,ylo,sonra; int hareket,yazili,sira,giden,cocukta,hata; pid_t p; } pk;
static void park_yaz(void){ FILE*f; if(pk.yazili&&mesafe(pk.la,pk.lo,pk.yla,pk.ylo)<10)return; if(!(f=fopen("yer.t","w")))return;
 fprintf(f,"%.6f %.6f %.0f\n",pk.la,pk.lo,pk.da); fclose(f); rename("yer.t","yer"); pk.yla=pk.la; pk.ylo=pk.lo; pk.yazili=1; pk.sira++; if(pk.hata<20)pk.sonra=0; }
static void park(const Konum*q,double yas){ if(!pk.g)return; int d; double su=acik();
 if(access(pk.ayar,R_OK)){ if(pk.sira){unlink("yer");pk.sira=pk.giden=pk.yazili=0;} pk.hareket=0; }
 else if(q&&yas<=12&&q->hAcc<=50){ pk.la=q->la; pk.lo=q->lo; pk.da=q->hAcc; if(q->vel>3)pk.hareket=1; if(pk.hareket&&q->vel<1)park_yaz(); }
 else if(pk.hareket)park_yaz();
 if(pk.p&&waitpid(pk.p,&d,WNOHANG)==pk.p){ pk.p=0; if(WIFEXITED(d)&&!WEXITSTATUS(d)){ pk.giden=pk.cocukta; pk.hata=0; if(pk.giden==pk.sira)unlink("yer"); }
  else { pk.hata++; pk.sonra=su+(WIFEXITED(d)&&WEXITSTATUS(d)==4?600:pk.hata<20?5:60); } }
 if(!pk.p&&pk.sira>pk.giden&&su>=pk.sonra){ pk.cocukta=pk.sira; pk.p=fork(); if(pk.p<0)pk.p=0;
  else if(!pk.p){ int f=open("park",O_CREAT|O_TRUNC|O_WRONLY,0600); if(f>=0){dup2(f,1);dup2(f,2);} execl(pk.g,pk.g,"park",pk.ayar,"yer",(char*)0); _exit(1); } } }
int main(int c,char**v){ if(c==4&&!strcmp(v[1],"medya"))return medya(v[2],v[3]);
 if(c==2&&!strcmp(v[1],"medya-oku")){ int n=fread(tampon,1,sizeof tampon-1,stdin); tampon[n]=0; char o[512]; medya_bul(tampon,o,sizeof o); puts(o); return 0; }

 if(c==4&&!strcmp(v[1],"ulke")){ puts(ulke(atof(v[2]),atof(v[3]))); return 0; }
 if(c>=3&&!strcmp(v[1],"bilgi")){ if(!harita(v[2])){fprintf(stderr,"harita acilamadi\n");return 1;} printf("%u\n",hr[0].tarih); return 0; }
 if(c<4)return 1; haritalar(v[2],v[3]);
 if(!strcmp(v[1],"sina")){ char s[256]; int on=-1; double la,lo,k,b; long t; while(fgets(s,256,stdin)&&sscanf(s,"%lf %lf %lf %lf %ld",&la,&lo,&k,&b,&t)==5){ Sonuc r=bul(la,lo,k,b,nl_saat(t),on); printf("%d %d %.1f\n",r.var,r.hiz,r.uz);} return 0; }
 if(!strcmp(v[1],"sina-rd")){ char t[256]; double x,y; while(hn&&hr[0].tip==1&&fgets(t,256,stdin)&&sscanf(t,"%lf %lf",&x,&y)==2){ int i=(int)floor((x-X0)/HUCRE),j=(int)floor((y-Y0)/HUCRE); if(i<0||j<0||i>=NX||j>=NY){puts("0 0 0");continue;} Sonuc r=tara(hr,j*NX+i,(x-X0-i*(double)HUCRE)*10,(y-Y0-j*(double)HUCRE)*10,0,0,12,-1,0); printf("%d %d %.1f\n",r.var,r.hiz,r.uz);} return 0; }
 if(strcmp(v[1],"calis")||c<5)return 1; /* calis NLHARITA ULKEKLASORU CIKTI [GONDERICI TELEGRAMAYARI] */
 if(c>6){ pk.g=v[5]; pk.ayar=v[6]; if(!access("yer",R_OK))pk.sira=1; }
 uint64_t im=imza(v[2],v[3]); const char*C=v[4]; char ul[4]="",ua[4]=""; int us=0;
 int on=-1,goster=0,aday=0,say=0,fazla=0,tur=0; double son_et=-1;
 for(;;){ if(getppid()==1)return 0; if(++tur%30==0&&imza(v[2],v[3])!=im)return 0; /* harita geldi: yeniden baslat */
  Konum q; double kyas=1e9; int kvar=0; char not[64]="gps-yok"; int h=0,yeni=0,duruyor=0,okundu=0; double hizim=0,bekle=3; long bl=bellek(); if(bl>=0&&bl<30000){yaz(C,goster,"bellek-az",0,0);sleep(15);continue;}
  double b0=acik(); int dv=dumpsys("location"); double gec=acik()-b0; bekle=gec*10; if(bekle<1)bekle=1; if(bekle>3)bekle=3; if(gec>1.5)bekle=30; /* sorgu, surenin en cok onda birini alsin */
  if(dv&&coz(tampon,&q)){ duruyor=q.vel<1; if(duruyor&&bekle<4)bekle=4; double yas=acik()-q.et; kvar=1; kyas=yas;
   if(yas>12)snprintf(not,sizeof not,"gps-eski"); else if(q.hAcc>25)snprintf(not,sizeof not,"gps-zayif");
   else { double km=q.vel*3.6,il=q.vel*(yas>3?3:yas<0?0:yas),la=q.la+cos(q.bear/57.29577951)*il/ENM,lo=q.lo+sin(q.bear/57.29577951)*il/(ENM*cos(q.la/57.29577951));
    const char*u=ulke(la,lo); if(*u&&strcmp(u,ul)){ if(strcmp(u,ua)){strcpy(ua,u);us=0;} if(++us>=5){strcpy(ul,u);yazu(ul);} } else us=0; /* sinirda gidip gelmesin */
    Sonuc r=bul(la,lo,km,q.bear,nl_saat(time(0)),on); okundu=yas<6; hizim=km; yeni=q.et!=son_et; son_et=q.et; if(r.var){on=r.yol;h=r.hiz;snprintf(not,sizeof not,h?"tamam":"limit-bilinmiyor");} else {on=-1;snprintf(not,sizeof not,"yol-yok");} } }
  park(kvar?&q:0,kyas);
  if(goster&&h&&duruyor)h=goster; /* park halinde iki yol arasinda gidip gelme */
  if(h==goster){aday=h;say=0;} else if(h==aday){ if(yeni||!h)say++; } else {aday=h;say=1;}
  if(h!=goster&&say>=(h?2:4)){goster=h;say=0;}
  if(!strcmp(not,"gps-yok")||!strcmp(not,"gps-eski"))bekle=15; /* asim: yalniz taze konumda ve gorunen limit su anki yolunkiyle ayniyken. 3 km/h ustunde baslar, limite inince biter (GPS titremesi) */
  if(!okundu||!goster||h!=goster)fazla=0; else if(hizim>kmsaat(goster)+3)fazla=1; else if(hizim<=kmsaat(goster))fazla=0;
  yaz(C,goster,not,fazla,(int)(hizim+.5)); usleep((useconds_t)(bekle*1e6)); } }
