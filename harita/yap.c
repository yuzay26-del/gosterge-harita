#include "ortak.h"
/* ham.bin -> hiz.dat : 1,5 m Douglas-Peucker, 500 m izgara */
typedef struct{double x,y;}P; static P p[70000]; static char tut[70000];
static Kayit*rec; static uint32_t*hc,nrec,cap; 
static void dp(int a,int b){ if(b<=a+1)return; double dx=p[b].x-p[a].x,dy=p[b].y-p[a].y,L=dx*dx+dy*dy,en=-1;int k=a;
 for(int i=a+1;i<b;i++){double t=L>0?((p[i].x-p[a].x)*dx+(p[i].y-p[a].y)*dy)/L:0;t=t<0?0:t>1?1:t;double u=p[i].x-p[a].x-t*dx,w=p[i].y-p[a].y-t*dy,d=u*u+w*w;if(d>en){en=d;k=i;}}
 if(en>2.25){tut[k]=1;dp(a,k);dp(k,b);} }
static void ekle(P a,P b,uint8_t v,uint8_t alt,uint16_t y){
 double x1=fmin(a.x,b.x)-PAY,x2=fmax(a.x,b.x)+PAY,y1=fmin(a.y,b.y)-PAY,y2=fmax(a.y,b.y)+PAY;
 for(int i=(int)floor((x1-X0)/HUCRE);i<=(int)floor((x2-X0)/HUCRE);i++)for(int j=(int)floor((y1-Y0)/HUCRE);j<=(int)floor((y2-Y0)/HUCRE);j++){
  if(i<0||j<0||i>=NX||j>=NY){fprintf(stderr,"disari\n");continue;}
  double ox=X0+i*(double)HUCRE,oy=Y0+j*(double)HUCRE; double q[4]={(a.x-ox)*10,(a.y-oy)*10,(b.x-ox)*10,(b.y-oy)*10};
  for(int k=0;k<4;k++)if(fabs(q[k])>32700){fprintf(stderr,"tasma\n");exit(1);}
  if(nrec==cap){cap=cap?cap*2:1<<20;rec=realloc(rec,cap*sizeof*rec);hc=realloc(hc,cap*4);}
  hc[nrec]=j*NX+i; rec[nrec++]=(Kayit){lrint(q[0]),lrint(q[1]),lrint(q[2]),lrint(q[3]),v,alt,y}; } }
int main(int c,char**v){ if(c!=2||atoi(v[1])<20200101)return 3; FILE*f=fopen("ham.bin","rb"); struct{uint32_t id;uint8_t v,a;uint16_t n;}h; long seg=0;
 while(fread(&h,8,1,f)==1){ if(fread(p,16,h.n,f)!=h.n)exit(2); memset(tut,0,h.n); tut[0]=tut[h.n-1]=1; dp(0,h.n-1);
  int o=0; uint16_t y=(uint16_t)((h.id*2654435761u)>>16);
  for(int i=1;i<h.n;i++)if(tut[i]){ double d=hypot(p[i].x-p[o].x,p[i].y-p[o].y); int k=(int)(d/2000)+1;
   for(int s=0;s<k;s++){P a={p[o].x+(p[i].x-p[o].x)*s/k,p[o].y+(p[i].y-p[o].y)*s/k},b={p[o].x+(p[i].x-p[o].x)*(s+1)/k,p[o].y+(p[i].y-p[o].y)*(s+1)/k};ekle(a,b,h.v,h.a,y);seg++;} o=i; } }
 uint32_t N=NX*NY,*ix=calloc(N+1,4); for(uint32_t i=0;i<nrec;i++)ix[hc[i]+1]++; for(uint32_t i=0;i<N;i++)ix[i+1]+=ix[i];
 uint32_t*yer=malloc(N*4);memcpy(yer,ix,N*4);Kayit*o=malloc(nrec*sizeof*o);for(uint32_t i=0;i<nrec;i++)o[yer[hc[i]]++]=rec[i];
 uint32_t mx=0;for(uint32_t i=0;i<N;i++)if(ix[i+1]-ix[i]>mx)mx=ix[i+1]-ix[i];
 Baslik b={{'Z','F','H','1'},(uint32_t)atoi(v[1]),NX,NY};f=fopen("hiz.dat","wb");fwrite(&b,sizeof b,1,f);fwrite(ix,4,N+1,f);fwrite(o,sizeof*o,nrec,f);fclose(f);
 printf("%ld kesit, %u kayit, hucrede en cok %u\n",seg,nrec,mx);return 0;}
