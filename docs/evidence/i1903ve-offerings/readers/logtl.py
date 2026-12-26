"""logtl.py LOG LO HI: every member's positions, silences and nearest offering in a stored log"""
import sys
from track import *
rid,lo,hi=sys.argv[1],float(sys.argv[2]),float(sys.argv[3])
r=ref(rid); act,sp=r.master(); pl=r.players(); tr=m.cor.tracks(r)
from collections import defaultdict
cs=defaultdict(list)
for e in r.events('Casts','Friendlies',check=False):
    t=r.fs(e['timestamp']); w=e.get('sourceID'); a=e.get('abilityGameID')
    if w in pl and a!=1 and lo<=t<=hi: cs[w].append((t,str(sp.get(a) or a)[:14]+('*' if e['type']=='begincast' else '')))
for p in pl:
    print('##',pl[p]['spec'])
    for q in tr.get(p,[]):
        t=q[0]
        if not lo<=t<=hi: continue
        n,d=min(((k,math.hypot(q[1]-x,q[2]-y)) for k,(x,y) in O.items()),key=lambda z:z[1])
        print(f" {t:.0f}({q[1]:.0f},{q[2]:.0f}){n}:{d:.0f}",end='')
    c=cs[p]; print('\n  casts:',' '.join(f"{t:.0f}:{n}" for t,n in c)[:1500])
