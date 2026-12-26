# hold.py: replay of the hold on both archives with what the member itself shows (health, the loss of the last seconds) and, apart, blows known ahead
# usage: hold.py <directory with on.sqlite (run 4) and ov.sqlite (run 2)>
from base import *
import sys
A={db:load(f'{sys.argv[1]}/{db}.sqlite',r) for db,r in(('on',4),('ov',2))}
V=[('35 only (health)',35,0,0,0),('35, loss 3 s',35,3,0,0),('50, loss 3 s to 35',50,3,0,0),('50, loss 4 s to 35',50,4,0,0),('60, loss 4 s to 35',60,4,0,0),('50, loss 4 s, blow 3 s',50,4,3,0),('50, loss 4 s, blow 6 s',50,4,6,0),('60, loss 4 s, blow 6 s',60,4,6,0)]
def track(m):
    pts=sorted([(a,b) for a,b in m['S']]+[(h[0],h[2]) for h in m['H'] if not h[3]]); m['pt']=[p[0] for p in pts]; m['ph']=[p[1] for p in pts]; m['T']=[h[0] for h in m['H']]
def rel(m,t,v):
    n,hx,lb,bl,_=v
    i=bisect.bisect_right(m['pt'],t)-1; hp=m['ph'][i] if i>=0 else 100
    if hp<=hx: return True
    b=bisect.bisect_right(m['T'],t)
    if lb:
        a=bisect.bisect_left(m['T'],t-lb); l=sum(h[4] for h in m['H'][a:b])
        if hp-l*3/lb<=35: return True
    if bl:
        e=bisect.bisect_right(m['T'],t+bl); l=sum(h[1] for h in m['H'][b:e] if h[1]>=20)
        if l and hp-l<=35: return True
    return False
if __name__=='__main__':
    for db,M in A.items():
        for m in M: track(m)
        nd=sum(len(deaths(m)) for m in M)
        for v in V:
            strict=late=n=fr=al=0; rf=free=0; tk=[0,0]
            for m in M:
                known={s for _,s in m['P']}
                for t in deaths(m):
                    if not [s for s in ready(m,t-.1) if s in known]: continue
                    n+=1; g=[rel(m,t-x,v) for x in(5,4,3,2,1.5,1,.6,.3,.1)]
                    strict+=not all(g); late+=not any(g[:-2])
                f=[a for a in m['T']]
                k=0;t=0
                while t<(m['T'][-1] if m['T'] else 0):
                    j=bisect.bisect_left(m['T'],t-3)
                    if j<len(m['T']) and m['T'][j]<t+1:
                        r=rel(m,t,v); al+=1; fr+=r
                        if m['spec'] in(104,250): tk[0]+=1; tk[1]+=r
                    t+=1
                l=-99
                for a,ty,j in m['E']:
                    if ty=='cast' and str(j.get('spell','')).isdigit() and int(j['spell']) in DEC.get(m['spec'],{}) and a-l>4: l=a; rf+=1; free+=rel(m,a,v)
            print(f"{db} {v[0]:24} deaths {nd}, one ready {n}: held at some moment of the last 5 s {strict}, held until 0.6 s before {late} | released {fr/al:.0%} of the fight, tanks {tk[1]/max(1,tk[0]):.0%} | refused spells {rf}, let go {free}")
