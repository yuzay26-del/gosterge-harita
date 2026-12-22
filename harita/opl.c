/* osmium OPL (konumlu yollar) -> ZFH2 ulke haritasi.   opl KOD TARIH CIKTI < yollar.opl
   Kayitlar: 2 m Douglas-Peucker, 1000 m hucre. Limiti yazilmamis yol yalniz limitli bir yola yakinsa saklanir
   (yanindaki yolun limitini almasin diye); uzaktakiler zaten gosterilmez. */
#include "ortak.h"
#include "ortak2.h"
typedef struct{double la,lo;}P;
#define ENP 70000
static P p[ENP]; static double X[ENP],Y[ENP]; static char tut[ENP];
typedef struct{float la1,lo1,la2,lo2; uint8_t v,a; uint16_t yol;}S;
static S*sg; static size_t ns,cs; static const char*KOD;
static int zone(const char*s,const char*b){ static const struct{const char*u;int kir,oto;}T[]={{"AT",100,130},{"BG",90,140},{"BY",90,110},{"CH",80,120},{"CZ",90,130},{"DE",100,255},{"DK",80,130},{"EE",90,0},{"ES",90,120},{"FI",80,0},{"FR",80,130},{"GR",90,130},{"HR",90,130},{"HU",90,130},{"IT",90,130},{"LT",90,0},{"LV",90,0},{"NO",80,0},{"PL",90,140},{"PT",90,120},{"RO",90,130},{"RS",80,130},{"SE",70,0},{"SI",90,130},{"SK",90,130},{"UA",90,130},{"BE-VLG",70,120},{"BE-WAL",90,120},{"BE-BRU",70,120},{"BE",0,120}};
 const char*n=strpbrk(b,"0123456789"); if(!strncmp(b,"zone",4)||(n==b)){ int k=n?atoi(n):0; return k>=5&&k<=130?(strncmp(s,"GB",2)?k:k+160):0; }
 if(!strncmp(s,"GB",2)||!strncmp(s,"UK",2)){ return !strcmp(b,"motorway")||!strcmp(b,"nsl_dual")?230:!strcmp(b,"nsl_single")?220:!strcmp(b,"nsl_restricted")?190:0; }
 if(!strcmp(b,"urban"))return !strncmp(s,"BY",2)?60:50;
 for(unsigned i=0;i<sizeof T/sizeof*T;i++)if(strlen(T[i].u)==(size_t)(b-1-s)&&!strncmp(s,T[i].u,b-1-s))return !strcmp(b,"rural")?T[i].kir:!strcmp(b,"motorway")?T[i].oto:0;
 return 0; }
static int hiz(const char*s){ if(!strcmp(s,"none"))return 255; if(s[0]>='0'&&s[0]<='9'){ char*z; double k=strtod(s,&z); while(*z==' ')z++; int n=(int)(k+.5);
   if(!strcmp(z,"mph"))return n>=5&&n<=80?160+n:0; if(*z&&strcmp(z,"km/h")&&strcmp(z,"kmh")&&strcmp(z,"kph"))return 0; return n>=5&&n<=160?n:0; }
 const char*c=strchr(s,':'); return c&&c-s>=2&&c-s<=6?zone(s,c+1):0; }
static void coz(char*s){ char*o=s; while(*s){ if(*s=='%'){ char*z; long u=strtol(s+1,&z,16); if(*z=='%'&&z>s+1){ *o++=u<128?u:'?'; s=z+1; continue; } } *o++=*s++; } *o=0; }
static void dp(int a,int b){ if(b<=a+1)return; double dx=X[b]-X[a],dy=Y[b]-Y[a],L=dx*dx+dy*dy,en=-1; int k=a;
 for(int i=a+1;i<b;i++){ double t=L>0?((X[i]-X[a])*dx+(Y[i]-Y[a])*dy)/L:0; t=t<0?0:t>1?1:t; double u=X[i]-X[a]-t*dx,w=Y[i]-Y[a]-t*dy,d=u*u+w*w; if(d>en){en=d;k=i;} }
 if(en>4){tut[k]=1;dp(a,k);dp(k,b);} }
static const char*YOL[]={"motorway","trunk","primary","secondary","tertiary","unclassified","residential","living_street","motorway_link","trunk_link","primary_link","secondary_link","tertiary_link"};
static long ny_,nlim;
static void yol(char*l){ char*id=l+1,*T=0,*N=0,*sv=0; for(char*q=strtok_r(l," \n",&sv);q;q=strtok_r(0," \n",&sv)){ if(*q=='T'&&q!=l)T=q+1; else if(*q=='N')N=q+1; }
 if(!T||!N)return; int tur=0,v=0,f=0,b=0,yasak=0,alan=0; sv=0;
 for(char*q=strtok_r(T,",",&sv);q;q=strtok_r(0,",",&sv)){ char*e=strchr(q,'='); if(!e)continue; *e++=0; coz(q); coz(e);
  if(!strcmp(q,"highway")){ for(int i=0;i<13;i++)if(!strcmp(e,YOL[i]))tur=1; if(!strcmp(e,"service"))tur=2; }
  else if(!strcmp(q,"maxspeed"))v=hiz(e); else if(!strcmp(q,"maxspeed:forward"))f=hiz(e); else if(!strcmp(q,"maxspeed:backward"))b=hiz(e);
  else if(!strcmp(q,"area"))alan=!strcmp(e,"yes"); else if(!strcmp(q,"motor_vehicle")||!strcmp(q,"motorcar"))yasak=!strcmp(e,"no"); }
 if(!f)f=v; if(!b)b=v; if(!tur||alan||yasak||(tur==2&&!f&&!b))return;
 int n=0; for(char*q=N;q&&*q&&n<ENP;){ char*x=strchr(q,'x'),*z=strchr(q,','); if(x&&(!z||x<z)){ char*y=strchr(x,'y'); if(y&&(!z||y<z)&&y>x+1){ p[n].lo=atof(x+1); p[n].la=atof(y+1); n++; } } q=z?z+1:0; }
 if(n<2)return; ny_++; if(f||b)nlim++; double k=ENM*cos(p[0].la/57.29577951308232); for(int i=0;i<n;i++){X[i]=(p[i].lo-p[0].lo)*k;Y[i]=(p[i].la-p[0].la)*ENM;tut[i]=0;} tut[0]=tut[n-1]=1; dp(0,n-1);
 uint16_t no=(uint16_t)(((uint32_t)strtoull(id,0,10)*2654435761u)>>16); int o=0;
 for(int i=1;i<n;i++)if(tut[i]){ if(ns==cs){cs=cs?cs*2:1<<20;sg=realloc(sg,cs*sizeof*sg);if(!sg)exit(4);} sg[ns++]=(S){p[o].la,p[o].lo,p[i].la,p[i].lo,f,b,no}; o=i; } }
/* limitli yollarin yakinligi: ~64 m bit izgara (enlem/boylam) */
static uint8_t*bt; static long bx,by; static double la0,lo0,dx64,dy64;
static int bit(long i,long j){ if(i<0||j<0||i>=bx||j>=by)return 0; size_t q=(size_t)j*bx+i; return bt[q>>3]>>(q&7)&1; }
static int gez(const S*s,int koy){ double L=hypot((s->la2-s->la1)*ENM,(s->lo2-s->lo1)*ENM*cos(s->la1/57.2957795)); int n=(int)(L/25)+1;
 for(int q=0;q<=n;q++){ long i=(long)((s->lo1+(s->lo2-s->lo1)*q/n-lo0)/dx64),j=(long)((s->la1+(s->la2-s->la1)*q/n-la0)/dy64);
  if(koy){ for(int a=-1;a<2;a++)for(int b=-1;b<2;b++)if(i+a>=0&&j+b>=0&&i+a<bx&&j+b<by){size_t w=(size_t)(j+b)*bx+i+a;bt[w>>3]|=1<<(w&7);} } else if(bit(i,j))return 1; } return 0; }
static Kayit*rec; static uint32_t*hc; static size_t nr,cr; static long NXX,NYY; static int J0;
static void ekle(double la1,double lo1,double la2,double lo2,const S*s){ double y1=la1*ENM,y2=la2*ENM; int a=(int)floor((fmin(y1,y2)-PAY)/H2),b=(int)floor((fmax(y1,y2)+PAY)/H2);
 for(int J=a;J<=b;J++){ double k=kx2(J),x1=(lo1-lo0)*k,x2=(lo2-lo0)*k; for(int i=(int)floor((fmin(x1,x2)-PAY)/H2);i<=(int)floor((fmax(x1,x2)+PAY)/H2);i++){ long j=J-J0; if(i<0||j<0||i>=NXX||j>=NYY)continue;
  double ox=i*H2,oy=J*H2,q[4]={(x1-ox)*10,(y1-oy)*10,(x2-ox)*10,(y2-oy)*10}; for(int w=0;w<4;w++)if(fabs(q[w])>32700){fprintf(stderr,"tasma\n");exit(1);}
  if(nr==cr){cr=cr?cr*2:1<<20;rec=realloc(rec,cr*sizeof*rec);hc=realloc(hc,cr*4);if(!rec||!hc)exit(4);} hc[nr]=j*NXX+i; rec[nr++]=(Kayit){lrint(q[0]),lrint(q[1]),lrint(q[2]),lrint(q[3]),s->v,s->a,s->yol}; } } }
int main(int c,char**v){ if(c!=4||strlen(v[1])!=2||atoi(v[2])<20200101)return 3; KOD=v[1]; char*l=0; size_t cl=0; while(getline(&l,&cl,stdin)>0)if(*l=='w')yol(l);
 if(!ns){fprintf(stderr,"yol yok\n");return 5;} double la1=-90,lo1=-180; la0=90;lo0=180; for(size_t i=0;i<ns;i++){ const S*s=sg+i; la0=fmin(la0,fmin(s->la1,s->la2)); la1=fmax(la1,fmax(s->la1,s->la2)); lo0=fmin(lo0,fmin(s->lo1,s->lo2)); lo1=fmax(lo1,fmax(s->lo1,s->lo2)); }
 lo0=floor(lo0*100-1)/100; J0=(int)floor(la0*ENM/H2)-1; la0-=.01; NYY=(int)floor(la1*ENM/H2)+2-J0; NXX=(long)((lo1-lo0)*kx2(J0)/H2)+2;
 if(NXX>19999||NYY>19999||NXX*NYY>25000000){fprintf(stderr,"alan cok buyuk %ldx%ld\n",NXX,NYY);return 6;}
 dy64=64/ENM; dx64=64/(ENM*cos(la1/57.2957795)); bx=(long)((lo1-lo0)/dx64)+2; by=(long)((la1-la0)/dy64)+2; bt=calloc((size_t)bx*by/8+1,1); if(!bt)return 4;
 for(size_t i=0;i<ns;i++)if(sg[i].v||sg[i].a)gez(sg+i,1);
 size_t at=0; for(size_t i=0;i<ns;i++){ const S*s=sg+i; if(!s->v&&!s->a&&!gez(s,0)){at++;continue;} double L=hypot((s->la2-s->la1)*ENM,(s->lo2-s->lo1)*ENM*cos(s->la1/57.2957795)); int k=(int)(L/1500)+1;
  for(int q=0;q<k;q++)ekle(s->la1+(double)(s->la2-s->la1)*q/k,s->lo1+(double)(s->lo2-s->lo1)*q/k,s->la1+(double)(s->la2-s->la1)*(q+1)/k,s->lo1+(double)(s->lo2-s->lo1)*(q+1)/k,s); }
 size_t N=NXX*NYY; uint32_t*ix=calloc(N+1,4),*yer=malloc(N*4); Kayit*o=malloc((nr+1)*sizeof*o); if(!ix||!yer||!o)return 4; for(size_t i=0;i<nr;i++)ix[hc[i]+1]++; for(size_t i=0;i<N;i++)ix[i+1]+=ix[i];
 memcpy(yer,ix,N*4); uint32_t mx=0; for(size_t i=0;i<nr;i++)o[yer[hc[i]]++]=rec[i]; for(size_t i=0;i<N;i++)if(ix[i+1]-ix[i]>mx)mx=ix[i+1]-ix[i];
 Baslik2 b={{'Z','F','H','2'},(uint32_t)atoi(v[2]),NXX,NYY,J0,(int32_t)lrint(lo0*1e7),{0},0}; memcpy(b.kod,KOD,2); FILE*f=fopen(v[3],"wb"); if(!f)return 7;
 fwrite(&b,sizeof b,1,f); fwrite(ix,4,N+1,f); fwrite(o,sizeof*o,nr,f); if(ferror(f)|fclose(f))return 7;
 printf("%s: %ld yol, %ld limitli (%%%.0f), %zu kayit, %zu kesit atlandi, hucrede en cok %u, izgara %ldx%ld\n",KOD,ny_,nlim,100.*nlim/ny_,nr,at,mx,NXX,NYY); return 0; }
