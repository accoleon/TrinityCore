"""Second by second round the draw of the pack beside the Spirit of Hunger 11000565 (route blood 8): each member's place, (yards to the tank / to the Spirit's whole walk).
usage: draw.py [RUN ...]"""
import sys,math
from logs import *
PACK=(11000505,11000535,11000529,11000525,11000530)
for run in sys.argv[1:] or RUNS:
    L=Log(run); c={s:L.spawn[s] for s in PACK if s in L.spawn}
    print(f"\n=== {run} pack "+(" ".join(f"{s}:{v.t:.0f}s({v.x:.0f},{v.y:.0f})last{v.last:.0f}" for s,v in c.items()) or "not fought")," Spirit",L.spawn.get(11000565) and L.spawn[11000565].t, "boss",[round(v.t) for s,v in L.spawn.items() if v.entry==241812])
    if not c: continue
    t0=min(v.t for v in c.values()); print("   s  "+" | ".join(L.spec[a].split("-")[1][:9] for a in L.members))
    for t in range(int(t0)-22,int(t0)+34,2):
        tk=L.at(L.tank,t); o=[]
        for a in L.members:
            p=L.at(a,t); o.append("-" if not p else f"{p[0]:.0f},{p[1]:.0f} ({'' if a==L.tank or not tk else f'{math.dist(p,tk):.0f}/'}{seg(p,SPIRIT):.0f})")
        print(f"{t-int(t0):4d} "+" | ".join(o))
