# predicted.py <archive.sqlite> <run>: the loss the rule expected in 3 s and in 8 s beside what arrived, for tanks and others, at the events of the rule
from base import *
import sys,statistics as S
B=C.defaultdict(list)
for m in load(sys.argv[1],int(sys.argv[2])):
    if m['spec']==268: continue
    H=m['H'];T=[h[0] for h in H]; f=lambda t,l:sum(h[1] for h in H[bisect.bisect_left(T,t):bisect.bisect_left(T,t+l)])
    k='tanks' if m['spec'] in(104,250) else 'others'
    for t,ty,j in m['E']:
        if ty=='defensive_hold': B[k,'3 s',min(4,int(j['ahead_3s_pct']//25))].append((j['ahead_3s_pct'],f(t,3),j['lost_pct'])); B[k,'8 s',min(5,int(j['ahead_pct']//40))].append((j['ahead_pct'],f(t,8),0))
        if ty=='defensive_worth': B[k,'press '+('danger' if j['endangered'] else 'bar'),0].append((j['loss_pct'],f(t,8),j['lost_pct']))
for k,v in sorted(B.items()): print(k[0],k[1],f"expected {S.median(x[0] for x in v):.0f}: arrived {S.median(x[1] for x in v):.0f}, lost in the 3 s before {S.median(x[2] for x in v):.0f} (n {len(v)})")
