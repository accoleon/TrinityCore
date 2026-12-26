"""burst.py ARCHIVE [LO HI]: each key's healer between LO and HI: seconds with Razor Dive, with Feast of Misery, with both; its worst 6 s; the puller's waits; seconds the healer's way was held; the healer farther than 25 yd from the tank."""
from reach import *
lo=int(sys.argv[2]) if len(sys.argv)>2 else 90; hi=int(sys.argv[3]) if len(sys.argv)>3 else 200
for k,(l,run,inst,s,e) in KEYS.items():
    g=guids(k,65)[0]; tk=guids(k,250)[0]; a=collections.defaultdict(collections.Counter); hits=[]
    for t,sp,hr in c.execute("select t,spell,health_removed from damage_taken where run_id=? and guid=? and t between ? and ?",(run,g,s+lo*1000,s+hi*1000)):
        a[int(sec(k,t))][sp]+=hr or 0; hits.append((t,hr or 0))
    dive={x for x in a if a[x][1238439] }; feast={x for x in a if a[x][1238725]}
    w=max(((sum(h for u,h in hits if t<=u<t+6000)),t) for t,_ in hits) if hits else (0,s)
    ch=[(round(sec(k,t)),p['result'],p.get('waits_ms',0)+p.get('wait_ms',0)) for t,_,p in rows(k,'pull','chain',s+lo*1000,s+hi*1000) if p.get('result','').startswith('healer_wait')]
    wr=collections.Counter(p['result'] for t,_,p in rows(k,'way','round',s+lo*1000,s+hi*1000,g) )
    H=series(k,g);HT=[r[0] for r in H];T=series(k,tk);TT=[r[0] for r in T]; far=0;hits=0
    for t in range(s+lo*1000,s+hi*1000,1000):
        x,y=at(H,HT,t),at(T,TT,t)
        if x and y and math.dist(x[1:4],y[1:4])>25: far+=1
    d=[f"{SPEC[MEMBERS[q][2]][:3]}@{sec(k,t):.0f}" for t,q,_ in rows(k,'death','died',s,s+230000)]
    print(l,f"dive {len(dive)} feast {len(feast)} both {len(dive&feast)} | worst 6 s {w[0]/1e6:.2f} M at {sec(k,w[1]):.0f} | far25 {far} s | waits {ch} | way {dict(wr)} | {d}")
