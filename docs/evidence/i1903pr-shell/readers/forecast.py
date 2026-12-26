# forecast.py (a Brewmaster's Stagger ticks left out: the hit counts them already)
# usage: forecast.py <archive> <run>: what was expected at each member in 3 s and in 8 s (event `defensive_forecast`, every 3 s in a fight) beside what arrived, by specialization
from base import *
import sys,statistics as S
N={104:'Guardian',250:'Blood',268:'Brewmaster'}
R=C.defaultdict(list)
for m in load(sys.argv[1],int(sys.argv[2])):
    H=[h for h in m['H'] if h[5]!=124255];T=[h[0] for h in H]; f=lambda t,l:sum(h[1] for h in H[bisect.bisect_left(T,t):bisect.bisect_left(T,t+l)])
    for t,ty,j in m['E']:
        if ty=='defensive_forecast':
            for w,k in((3,'_3s_pct'),(8,'_pct')):
                e=j['ahead'+k]; a=f(t,w)
                if e>=5 or a>=5: R[N.get(m['spec'],'other '+str(m['spec'])),w].append((e,a,j['swings'+k],j['arriving'+k]))
for (n,w),v in sorted(R.items()):
    md=[S.median(x[i] for x in v) for i in range(2)]; mn=[S.mean(x[i] for x in v) for i in range(4)]
    print(f"{n} {w} s: n {len(v)} median expected {md[0]:.0f} arrived {md[1]:.0f} ratio {md[0]/max(md[1],.1):.2f} | mean expected {mn[0]:.0f} (swings {mn[2]:.0f}, arriving {mn[3]:.0f}, casts and ticks {mn[0]-mn[2]-mn[3]:.0f}) arrived {mn[1]:.0f} ratio {mn[0]/max(mn[1],.1):.2f}")
