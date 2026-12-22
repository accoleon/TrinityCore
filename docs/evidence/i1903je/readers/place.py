"""place.py WAVE.pkl...: the healer's yards to the tank and members within 10 yd of it, every 4 s, three Restoration references and ours (references: second 0 = first Feast tick - 8)."""
import sys; sys.path.insert(0,'rd')
from common import *
import math
from lib import ref
def show(n,pos):
    for m in pos: pos[m].sort()
    def at(m,t):
        v=pos.get(m) or []; p=min(v,key=lambda p:abs(p[0]-t),default=None); return p if p and abs(p[0]-t)<2.1 else None
    o=[]
    for t in range(-10,61,4):
        h=at('healer',t); k=at('tank',t)
        if not h: o.append('--'); continue
        near=sum(1 for m in pos if m!='healer' and at(m,t) and math.dist(at(m,t)[1:3],h[1:3])<=10)
        o.append(f"{math.dist(h[1:3],k[1:3]):.0f}/{near}" if k else f"?/{near}")
    print(f"{n:9}"," ".join(f"{x:>5}" for x in o))
print("second   "," ".join(f"{t:>5}" for t in range(-10,61,4)))
for k,T0 in (("26582959",31),("27596246",37),("27700909",36)):
    r=ref(k); pl=r.players(); who={a:p['role'] if p['role']!='dps' else p['spec'] for a,p in pl.items()}; pos=C.defaultdict(list)
    for dt,tt in (("Casts","Friendlies"),("DamageTaken","Friendlies"),("DamageTaken","Enemies"),("Healing","Friendlies"),("Resources","Friendlies")):
        try: evs=r.events(dt,tt,check=False)
        except Exception: continue
        for e in evs:
            if e.get('x') is None: continue
            a=e.get('sourceID') if e.get('resourceActor')==1 else e.get('targetID')
            if a in who: pos[who[a]].append((r.fs(e['timestamp'])-T0,e['x']/100,e['y']/100))
    show(k,pos)
for f in sys.argv[1:]:
    for n,P in pickle.load(open(f,'rb')).items():
        pos=C.defaultdict(list)
        for s,m,x,y in P['pos']: pos[m].append((s,x,y))
        show(n,pos)
