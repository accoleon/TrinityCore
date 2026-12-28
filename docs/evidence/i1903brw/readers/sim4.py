from sim2 import *
import sim, sim2
def av(w,avoided):
    rec={};o=[]
    for t,h,src in mel:
        a=h in(0,7)
        if a or not avoided: rec[src]=t
        if a: o.append((t,sum(1 for v in rec.values() if t-v<=w)))
    return o
P={'pow5':lambda n:.5**min(n-1,5),'recip':lambda n:1/(1+.5*min(n-1,5))}
for avoided in(False,True):
  for w in(.1,.25,.5,1,2,3,5):
    a=av(w,avoided); sim.avoid=a; sim2.avoid=a; o=[]
    for f,r in P.items():
        v,_=sim.run(r,20.,2,PB,bob='all'); c,_=sim.run(r,90.,2,CI,ht=False,hasted=False); b=sim2.cd(BOBc,120,r)
        o.append(f"{f} mean {sum(r(n) for _,n in a)/len(a):.2f} PB {len(v)}/{sum(x for _,x in v):.0f} CI {len(c)}/{sum(x for _,x in c):.0f} BOB {len(b)}/{sum(x for _,x in b)}")
    print('S4','avoided-only' if avoided else 'all-swings',w,' | '.join(o))
