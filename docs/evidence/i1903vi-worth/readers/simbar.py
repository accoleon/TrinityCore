"""simbar.py FILE.sqlite...: the bar rule played over the forecasts of our keys (`defensive_forecast`, one in about 3 s): presses a minute of fight, what landed in the 8 s after a press and its share of the best 8 s within the recovery, for floors and shares of the usual best."""
import sqlite3,json,sys,collections as C,statistics as S,bisect
F=[]
for f in sys.argv[1:]:
    c=sqlite3.connect(f); role=dict(c.execute('select guid,role from keystone_member')); H=C.defaultdict(list)
    for t,g,p in c.execute('select t,guid,100.0*(health_removed+absorbed+blocked)/max_hp from damage_taken where max_hp>0 order by t'): H[g].append((t,p or 0))
    Q=C.defaultdict(list)
    for t,g,p in c.execute("select t,guid,payload from event_row where type='defensive_forecast' order by t"):
        if role.get(g)!='tank' and g in H: Q[g].append((t,json.loads(p)['ahead_pct']))
    for g,q in Q.items():
        T=[x[0] for x in H[g]]; cum=[0]
        for x in H[g]: cum.append(cum[-1]+x[1])
        F.append([(t,a,cum[bisect.bisect_left(T,t+8000)]-cum[bisect.bisect_left(T,t)]) for t,a in q])
def sim(cd,share,floor):
    n=0; sec=0; L=[]; sh=[]
    for q in F:
        t0=q[0][0]; blocks=C.defaultdict(float); back=0; sec+=len(q)*3
        usual=None; seen=-1
        for t,a,l in q:
            b=(t-t0)//5000; 
            if b!=seen and a>0:
                seen=b; m=max(blocks,default=0); k=max(1,cd//5); v=[max(blocks.get(j,0) for j in range(i,min(m,i+k))) for i in range(m-(k+1)//2+1) if blocks.get(i,0)>0 and i<m]
                usual=S.mean(v) if v else None
            blocks[b]=max(blocks[b],a)
            least=45*min(1,cd/90); bar=max(least,60 if usual is None else floor if floor else share*usual)
            if t>=back and a>=bar:
                n+=1; L.append(l); w=[x[2] for x in q if t<=x[0]<t+cd*1000]; sh.append(l/max(w) if max(w)>5 else 1); back=t+cd*1000
    return f"{n/(sec/60):.2f}/m landed {S.mean(L):.0f} share {S.mean(sh):.2f}"
for cd in(15,42,87,110): print(cd,{k:sim(cd,*v) for k,v in dict(floor=(0,45*min(1,cd/90)),s6=(.6,0),s7=(.7,0),s8=(.8,0),s9=(.9,0)).items()})
