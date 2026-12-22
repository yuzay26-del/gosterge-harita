import sqlite3,struct,sys,time
c=sqlite3.connect('file:'+sys.argv[1]+'?mode=ro',uri=True); t=time.time(); n=0; atla=0
HARIC=('FP','VP','VZ','BUS','VDF','VDA','VDV','VV','CADO','VBK_')
f=open('ham.bin','wb',1<<20)
for g,w,m,b,a,bst in c.execute("select geom,WVK_ID,MAXSHD,BEGINTIJD,MAXSHD_ALT,BST_CODE from Snelheden where MAXSHD!='NVT'"):
    if bst in HARIC: continue
    v=0 if m=='NOA' else int(m); alt=a or 0
    assert (b is None)==(a is None) and v%5==0
    if v==130 and not alt and bst!='HR': v,alt=100,130
    env={0:0,1:32,2:48,3:48,4:64}[(g[3]>>1)&7]; o=8+env
    if g[o]!=1: atla+=1; continue
    ty,k=struct.unpack_from('<II',g,o+1)
    if ty!=2: atla+=1; continue
    f.write(struct.pack('<IBBH',w&0xffffffff,v//5,alt//5,k)+g[o+9:o+9+16*k]); n+=1
f.close(); print(n,'parca',atla,'atlanan',round(time.time()-t),'s')
