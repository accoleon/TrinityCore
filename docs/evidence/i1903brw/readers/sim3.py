from sim2 import *
import sim, collections
def av(w):
    recent={};o=[]
    for t,h,src in mel:
        recent[src]=t; n=sum(1 for v in recent.values() if t-v<=w)
        if h in(0,7,8) and (h!=8): o.append((t,n))
    return o
P=lambda c,m:(lambda n:c**min(n-1,m))
forms={'pow5':P(.5,5),'recip':lambda n:1/(1+.5*min(n-1,5)),'0.4':lambda n:.4,'0.5':lambda n:.5,'0.6':lambda n:.6,'0.8':lambda n:.8,'flat1':lambda n:1.0}
import sim2
for w in [.05,.25,.5,1,1.5,2,3,5]:
    a=av(w); sim.avoid=a; sim2.avoid=a
    for f in (forms if w==2 else ['pow5','recip']):
        r=forms[f]; 
        v,wa=sim.run(r,20.,2,PB,bob='all'); c,wc=sim.run(r,90.,2,CI,ht=False,hasted=False)
        fb=sim2.cd(FB,330,r); bb=sim2.cd(BOBc,120,r)
        print(f"W{w} {f:6} mean {sum(r(n) for _,n in a)/len(a):.2f} PB {len(v)}/{sum(x for _,x in v):.0f}s w{wa:.0f} CI {len(c)}/{sum(x for _,x in c):.0f}s w{wc:.0f} FB {len(fb)}/{sum(x for _,x in fb)} BOB {len(bb)}/{sum(x for _,x in bb)}")
