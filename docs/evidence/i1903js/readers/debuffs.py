"""debuffs.py REF: every aura applied to a player within 0.6 s of an Earthquake cast's begin or end in a stored retail run"""
import sys
from refmat import *
for sel in sys.argv[1:]:
    r=ref(sel); act,ab=r.master(); pl=r.players(); casts=[(r.fs(e['timestamp']),e['type']) for e in r.events('Casts','Enemies',1100,1700,check=False) if e.get('abilityGameID')==1296722]; print(sel,casts[:6])
    n=C.Counter()
    for k,s in (('Debuffs','Friendlies'),('Buffs','Friendlies')):
        try: ev=r.events(k,s,1100,1700,check=False)
        except Exception as x: print(k,s,str(x)[:80]); continue
        for e in ev:
            t=r.fs(e['timestamp'])
            for c,ty in casts:
                if abs(t-c)<.6 and e['type'].startswith('apply') and act.get(e.get('sourceID'),{}).get('type')!='Player': n[(k,ty,e['abilityGameID'],ab.get(e['abilityGameID'],{}).get('name') if isinstance(ab.get(e['abilityGameID']),dict) else ab.get(e['abilityGameID']))]+=1
    print(n.most_common(20))
