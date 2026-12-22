"""ex.py WORKDIR BOSS SPEC CAUSE-RE [N] [STEP] : the longest idle stretches of a cause with the member's rows round them."""
import re,sys,json,collections as C
W=sys.argv[1]; argv=sys.argv; 
from why import cause,ALL as O
def run(boss,spec,rx,n,step=1):
    L=[]
    for x in O:
        if x['boss']!=boss or x['spec']!=spec or x['build'].startswith('58ad') or x['alive'][0][1]<20: continue
        for l,s,a in cause.causes(x):
            if re.search(rx,l): L.append((s,a,x,l))
    L.sort(key=lambda z:-z[0]); print(len(L),'cases',round(sum(l[0] for l in L)),'s')
    for s,a,x,l in L[::step][:n]:
        print(f"\n=== {x['run']} enc {x['enc']} +{x['level']} {spec} t={a:.1f} {l} {s:.1f}s")
        for t,k,p,px,py in x['ev']:
            if a-2.5<=t<=a+max(s,3)+1.5 and not re.match('resource|rotation.cast_ver|cooldown|damage|aura|heal|defensive.eval|metrics|dispel|timeline.def',k): print(f"   {t-a:6.1f} {k} ({px and round(px,1)},{py and round(py,1)}) {p[:300]}")
if __name__=='__main__': run(argv[2],argv[3],argv[4],int(argv[5]) if len(argv)>5 else 2,int(argv[6]) if len(argv)>6 else 1)
