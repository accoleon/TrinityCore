"""refpos.py FROM TO [ENTRY...]: places (world) of the reference's creatures where the log has them (damage rows of their own or on them)"""
import sys
from refmat import *
r=ref('26582959'); act,_=r.master(); pl=r.players(); a,b=float(sys.argv[1]),float(sys.argv[2]); want={int(x) for x in sys.argv[3:]}; seen={}
for kind,side in (('DamageDone','Friendlies'),('DamageTaken','Friendlies'),('Healing','Friendlies'),('Casts','Enemies'),('Buffs','Enemies'),('Casts','Friendlies')):
    try: ev=r.events(kind,side,a,b,check=False)
    except Exception as x: print(kind,side,x); continue
    for e in ev:
        if e.get('x') is None: continue
        w='source' if e.get('resourceActor')==1 else 'target'; g=e.get(w+'ID')
        if g in pl or g is None: continue
        k=(act.get(g,{}).get('gameID'),g,e.get(w+'Instance') or 0); t=r.fs(e['timestamp'])
        if not want or k[0] in want: seen.setdefault(k,[]).append((round(t,1),round(e['y']/100,0),round(-e['x']/100,0)))
for k,v in sorted(seen.items(),key=lambda x:x[1][0]): v.sort(); print(k,act[k[1]].get('name'),v[:4])
