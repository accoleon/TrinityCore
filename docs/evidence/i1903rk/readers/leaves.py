"""leaves.py SIDES.pkl TAG 1.402 0.5: the last creatures of route pull 33 as `BotPrepOrders::UpdateLeftover` samples them (0.5 s, SmoothedRate): seconds before the last death at which the longest-living one is said to die within 4 s and within
8.7 s; health = the damage it takes until its death."""
import sys; sys.path.insert(0,'/tmp/rk'); import slib, collections as C, math
S=slib.load(sys.argv[1]); PACK=(245146,245143,245145,245190,245139)
TAU=float(sys.argv[3]); STEP=float(sys.argv[4])
for a in ('aa','ab','ac','ad'):
    s=S[sys.argv[2]+a]; o={b[0]:b for b in s.s['boss']}[244100][2]
    g=[x for x,t in s.kill.items() if s.ent[x] in PACK and 130<t-o<216]; end=max(s.kill[x] for x in g); D={x:[(y[0],y[3]) for y in s.s['d'] if y[5]==x] for x in g}
    out={}; rate=C.defaultdict(float); n=C.Counter(); t=o+118; rows=[]
    while t<end:
        t+=STEP; worst=0
        for x in g:
            if s.kill[x]<=t: continue
            lost=sum(v for u,v in D[x] if t-STEP<u<=t); left=sum(v for u,v in D[x] if u>t); r=lost/STEP
            rate[x]=r if not n[x] else rate[x]+(r-rate[x])*(1-math.exp(-STEP/TAU)); n[x]+=1
            worst=max(worst,left/rate[x] if rate[x]>0 else 999)
        if worst: rows.append((t,worst))
    for w in (4.0,8.7):
        f=next((t for t,v in rows if v<=w),None); out[w]=end-f if f else 0
    print(sys.argv[2]+a,'last death +%.0f'%(end-o),'leaves %.1f s before it (4 s), %.1f s (8.7 s)'%(out[4.0],out[8.7]))
