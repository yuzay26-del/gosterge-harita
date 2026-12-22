# Natural Earth 10m (kamu mali) -> ulke.h : 0,02 derecelik satir satir RLE ulke tablosu
import json,sys
from shapely.geometry import shape,box,Polygon,MultiPolygon,LineString
from shapely.ops import unary_union
t=json.load(open('package/countries-10m.json')); sc,tr=t['transform']['scale'],t['transform']['translate']
arc=[]
for a in t['arcs']:
    x=y=0; o=[]
    for d in a: x+=d[0]; y+=d[1]; o.append((x*sc[0]+tr[0],y*sc[1]+tr[1]))
    arc.append(o)
def halka(r):
    o=[]
    for i in r: a=arc[i] if i>=0 else arc[~i][::-1]; o+=a if not o else a[1:]
    return o
AD={'Albania':'AL','Andorra':'AD','Austria':'AT','Belarus':'BY','Belgium':'BE','Bosnia and Herz.':'BA','Bulgaria':'BG','Croatia':'HR','Cyprus':'CY','N. Cyprus':'CY','Dhekelia':'CY','Akrotiri':'CY','Cyprus U.N. Buffer Zone':'CY','Czechia':'CZ','Denmark':'DK','Estonia':'EE','Faeroe Is.':'FO','Finland':'FI','Åland':'FI','France':'FR','Georgia':'GE','Germany':'DE','Greece':'GR','Guernsey':'GG','Jersey':'GG','Hungary':'HU','Iceland':'IS','Ireland':'IE','Isle of Man':'IM','Italy':'IT','San Marino':'IT','Vatican':'IT','Kosovo':'XK','Latvia':'LV','Liechtenstein':'LI','Lithuania':'LT','Luxembourg':'LU','Macedonia':'MK','North Macedonia':'MK','Malta':'MT','Moldova':'MD','Monaco':'MC','Montenegro':'ME','Netherlands':'NL','Norway':'NO','Poland':'PL','Portugal':'PT','Romania':'RO','Serbia':'RS','Slovakia':'SK','Slovenia':'SI','Spain':'ES','Gibraltar':'ES','Sweden':'SE','Switzerland':'CH','Turkey':'TR','Ukraine':'UA','United Kingdom':'GB'}
KUTU=box(-25,34,46,72); g={}; goren=set()
for f in t['objects']['countries']['geometries']:
    n=f['properties']['name']
    if n not in AD: 
        k='??'
    else: k=AD[n]; goren.add(n)
    if not f.get('type'): continue
    ps=f['arcs'] if f['type']=='MultiPolygon' else [f['arcs']]
    for p in ps:
        if len(halka(p[0]))<4: continue
        q=Polygon(halka(p[0]),[x for x in map(halka,p[1:]) if len(x)>3]).buffer(0)
        q=q.intersection(KUTU)
        if not q.is_empty: g.setdefault(k,[]).append(q)
print('eslesmeyen',set(AD)-goren)
kod=sorted(k for k in g if k!='??'); G={k:unary_union(v) for k,v in g.items()}
D=.02; NX=round(71/D); NY=round(38/D)
sat=[]
for j in range(NY):
    y=34+(j+.5)*D; L=[]
    for k in kod+['??']:
        b=G[k].bounds
        if not b[1]<=y<=b[3]: continue
        s=G[k].intersection(LineString([(-25,y),(46,y)]))
        for q in getattr(s,'geoms',[s]):
            if q.is_empty or q.geom_type!='LineString': continue
            a,c=sorted((q.coords[0][0],q.coords[-1][0])); a=round((a+25)/D); c=round((c+25)/D)
            if c>a: L.append((a,c,0 if k=='??' else kod.index(k)+1))
    L.sort(); r=[]; u=0
    for a,c,k in L:
        a=max(a,u)
        if c<=a: continue
        if r and r[-1][1]==k and u==a: u=c; continue
        if a>u: r.append((u,0))
        r.append((a,k)); u=c
    if u<NX: r.append((u,0))
    m=[]
    for a,k in r:
        if not m or m[-1][1]!=k: m.append((a,k))
    sat.append(m)
ix=[0]; v=[]
for m in sat: v+=[a<<6|k for a,k in m]; ix.append(len(v))
assert len(kod)<64 and NX<1024*4
open('/home/claude/g/ulke.h','w').write('/* sinir.py uretir. Kaynak: Natural Earth 10m, kamu mali */\n#define UD .02\n#define UNX %d\n#define UNY %d\nstatic const char ukod[][3]={"",%s};\nstatic const uint32_t uix[]={%s};\nstatic const uint32_t uv[]={%s};\n'%(NX,NY,','.join('"%s"'%k for k in kod),','.join(map(str,ix)),','.join(map(str,v))))
print(len(kod),len(v),NX,NY)
