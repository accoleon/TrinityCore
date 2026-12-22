"""refway.py FROM TO: the reference players' logged places (world x, y) by second"""
import sys,collections as C
from refmat import *
r=ref('26582959'); pl=r.players(); a,b=float(sys.argv[1]),float(sys.argv[2]); spec={g:i['spec'].split('-')[-1][:6] for g,i in pl.items()}; P=C.defaultdict(dict)
for kind,side in (('DamageDone','Friendlies'),('DamageTaken','Friendlies'),('Healing','Friendlies'),('Casts','Friendlies')):
    try: ev=r.events(kind,side,a,b,check=False)
    except Exception as x: print(kind,x); continue
    for e in ev:
        if e.get('x') is None: continue
        g=e['sourceID'] if e.get('resourceActor')==1 else e.get('targetID')
        if g in pl: P[int(r.fs(e['timestamp']))][spec[g]]=(round(-e['y']/100) if 0 else e['x'],e['y'])
for s in sorted(P): print(s,{k:v for k,v in P[s].items()})
