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
static uint32_t htarih; static ino_t hino; static const Kayit*rec; static const uint32_t*ix; static uint32_t nrec;
static int harita(const char*y){ int f=open(y,O_RDONLY); struct stat s; if(f<0||fstat(f,&s))return 0;
 const char*m=mmap(0,s.st_size,PROT_READ,MAP_SHARED,f,0); close(f); if(m==MAP_FAILED)return 0;
 const Baslik*b=(const void*)m; if(memcmp(b->im,"ZFH1",4)||b->nx!=NX||b->ny!=NY)return 0;
 if(s.st_size<(off_t)(sizeof*b+4ull*(NX*NY+1)))return 0; ix=(const void*)(m+sizeof*b); rec=(const void*)(ix+NX*NY+1); nrec=ix[NX*NY];
htarih=b->tarih; hino=s.st_ino;
for(uint32_t i=0;i<NX*NY;i++)if(ix[i+1]<ix[i])return 0;
 return (uint64_t)s.st_size==sizeof*b+4ull*(NX*NY+1)+(uint64_t)nrec*sizeof*rec; }
static void rd(double la,double lo,double*x,double*y){ double p=.36*(la-52.15517440),l=.36*(lo-5.38720621);
 *x=155000+190094.945*l-11832.228*p*l-114.221*p*p*l-32.391*l*l*l-.705*p-2.340*p*p*p*l-.608*p*l*l*l-.008*l*l+.148*p*p*l*l*l;
 *y=463000+309056.544*p+3638.893*l*l+73.077*p*p-157.984*p*l*l+59.788*p*p*p+.433*l-6.439*p*p*l*l-.032*p*l+.092*l*l*l*l-.054*p*l*l*l*l; }
static int nl_saat(time_t t){ struct tm g; gmtime_r(&t,&g); int yz=0,ay=g.tm_mon;
 if(ay>2&&ay<9)yz=1; else if(ay==2||ay==9){ int pz=g.tm_mday-g.tm_wday, son=pz+((31-pz)/7)*7; int sonra=g.tm_mday>son||(g.tm_mday==son&&g.tm_hour>=1); yz=ay==2?sonra:!sonra; }
 return (g.tm_hour+1+yz)%24; }
typedef struct { int var; int yol,hiz; double uz; } Sonuc;
static Sonuc bul(double x,double y,double kmh,double yon,int saat,int onceki){ Sonuc e={0,-1,0,1e9}; double en=1e9;
 int i=(int)floor((x-X0)/HUCRE),j=(int)floor((y-Y0)/HUCRE); if(i<0||j<0||i>=NX||j>=NY)return e;
 double px=(x-X0-i*(double)HUCRE)*10,py=(y-Y0-j*(double)HUCRE)*10; uint32_t h=j*NX+i;
 for(uint32_t k=ix[h];k<ix[h+1];k++){ const Kayit*r=rec+k; double dx=r->x2-r->x1,dy=r->y2-r->y1,L=dx*dx+dy*dy;
  double t=L>0?((px-r->x1)*dx+(py-r->y1)*dy)/L:0; t=t<0?0:t>1?1:t; double d=hypot(px-r->x1-t*dx,py-r->y1-t*dy)/10;
  if(d>30)continue; int hz=(r->alt&&(saat<6||saat>=19)?r->alt:r->v)*5; double m=d;
  if(kmh>8&&L>0){ double a=atan2(dx,dy)*57.29577951-yon; a=fabs(fmod(fmod(a,180)+180,180)); if(a>90)a=180-a; if(a>50)m+=40; else m+=a*.35; }
  if(hz&&kmh>hz+30)m+=8; if(hz&&hz>=100&&kmh>8&&kmh<45)m+=4; if(r->yol==onceki)m-=4;
  if(m<en){en=m;e=(Sonuc){1,r->yol,hz,d};} }
 if(en>32)e.var=0; return e; }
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
static void yaz(const char*d,int hiz,const char*not,int fazla,int km){ char g[256]; snprintf(g,sizeof g,"%s.t",d); FILE*f=fopen(g,"w"); if(!f)return; fprintf(f,"%d %s %d %d\n",hiz,not,fazla,km); fclose(f); rename(g,d); }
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
int main(int c,char**v){ if(c==4&&!strcmp(v[1],"medya"))return medya(v[2],v[3]);
 if(c==2&&!strcmp(v[1],"medya-oku")){ int n=fread(tampon,1,sizeof tampon-1,stdin); tampon[n]=0; char o[512]; medya_bul(tampon,o,sizeof o); puts(o); return 0; }
  if(c<3||!harita(v[2])){fprintf(stderr,"harita acilamadi\n");return 1;}
 if(!strcmp(v[1],"sina")){ char s[256]; int on=-1; double la,lo,k,b; long t; while(fgets(s,256,stdin)&&sscanf(s,"%lf %lf %lf %lf %ld",&la,&lo,&k,&b,&t)==5){ double x,y; rd(la,lo,&x,&y); Sonuc r=bul(x,y,k,b,nl_saat(t),on); printf("%d %d %.1f\n",r.var,r.hiz,r.uz);} return 0; }
 if(!strcmp(v[1],"bilgi")){ printf("%u\n",htarih); return 0; }
 if(!strcmp(v[1],"sina-rd")){ char s[256]; double x,y; while(fgets(s,256,stdin)&&sscanf(s,"%lf %lf",&x,&y)==2){ Sonuc r=bul(x,y,0,0,12,-1); printf("%d %d %.1f\n",r.var,r.hiz,r.uz);} return 0; }
 if(!strcmp(v[1],"oku")){ int n=fread(tampon,1,sizeof tampon-1,stdin); tampon[n]=0; Konum q; if(!coz(tampon,&q)){puts("yok");return 0;} double x,y; rd(q.la,q.lo,&x,&y); printf("%.6f %.6f %.1f %.3f %.1f %.1f | %.1f %.1f\n",q.la,q.lo,q.hAcc,q.et,q.vel,q.bear,x,y); return 0; }
 if(strcmp(v[1],"calis")||c<4)return 1;
 int on=-1,goster=0,aday=0,say=0,fazla=0; double son_et=-1; 
 for(;;){ if(getppid()==1)return 0; { static int tur; struct stat z; if(++tur%30==0&&!stat(v[2],&z)&&z.st_ino!=hino)return 0; /* harita yenilendi: yeniden baslat */ } Konum q; char not[64]="gps-yok"; int h=0,yeni=0,duruyor=0,okundu=0; double hizim=0;
  if(c>4){ FILE*a=fopen(v[4],"r"); int k=a?fgetc(a):'0'; if(a)fclose(a); if(k!='1'){ goster=aday=say=0; on=-1; yaz(v[3],0,"android-auto-kapali",0,0); sleep(5); if(getppid()==1&&access(v[4],F_OK))return 0; continue; } }
  double bekle=3; long bl=bellek(); if(bl>=0&&bl<30000){yaz(v[3],goster,"bellek-az",0,0);sleep(15);continue;}
  double b0=acik(); int dv=dumpsys("location"); double gec=acik()-b0; bekle=gec*10; if(bekle<1)bekle=1; if(bekle>3)bekle=3; if(gec>1.5)bekle=30; /* sorgu, surenin en cok onda birini alsin */
  if(dv&&coz(tampon,&q)){ duruyor=q.vel<1; if(duruyor&&bekle<4)bekle=4; double yas=acik()-q.et;
   if(yas>12)snprintf(not,sizeof not,"gps-eski"); else if(q.hAcc>25)snprintf(not,sizeof not,"gps-zayif");
   else { double x,y; rd(q.la,q.lo,&x,&y); double km=q.vel*3.6; x+=sin(q.bear/57.29577951)*q.vel*(yas>3?3:yas<0?0:yas); y+=cos(q.bear/57.29577951)*q.vel*(yas>3?3:yas<0?0:yas);
    Sonuc r=bul(x,y,km,q.bear,nl_saat(time(0)),on); okundu=yas<6; hizim=km; yeni=q.et!=son_et; son_et=q.et; if(r.var){on=r.yol;h=r.hiz;snprintf(not,sizeof not,h?"tamam":"limit-bilinmiyor");} else {on=-1;snprintf(not,sizeof not,"yol-yok");} } }
  if(goster&&h&&duruyor)h=goster; /* park halinde iki yol arasinda gidip gelme */
  if(h==goster){aday=h;say=0;} else if(h==aday){ if(yeni||!h)say++; } else {aday=h;say=1;}
  if(h!=goster&&say>=(h?2:4)){goster=h;say=0;}
  if(!strcmp(not,"gps-yok")||!strcmp(not,"gps-eski"))bekle=15; /* asim: yalniz taze konumda ve gorunen limit su anki yolunkiyle ayniyken. 3 km/h ustunde baslar, limite inince biter (GPS titremesi) */
  if(!okundu||!goster||h!=goster)fazla=0; else if(hizim>goster+3)fazla=1; else if(hizim<=goster)fazla=0;
  yaz(v[3],goster,not,fazla,(int)(hizim+.5)); usleep((useconds_t)(bekle*1e6)); } }
