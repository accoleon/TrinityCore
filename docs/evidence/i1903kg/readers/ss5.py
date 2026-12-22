"""Target of the Slayer's Strike that follows a Cleave by 470-600 ms: the Cleave cast's own target, the target of the last Mortal Strike/Overpower/Execute/Slam cast, or another; by enemies struck. Ours: the same, without delay."""
from lib import *
import sqlite3
T=defaultdict(Counter)
E=defaultdict(Counter)
for x in RUNS:
    try: r=ref(x); pl=r.players()
    except Exception: continue
    for a,v in pl.items():
        if v['spec']!='Warrior-Arms': continue
        D=[e for e in r.events('DamageTaken','Enemies',check=False) if e.get('sourceID')==a and e['type']=='damage' and not e.get('tick')]
        if len(D)<500: continue
        Cc=[e for e in r.events('Casts','Friendlies',check=False) if e.get('sourceID')==a and e['type']=='cast']
        cl=[c for c in Cc if c['abilityGameID']==845]
        for s in (e for e in D if e['abilityGameID']==445579):
            c=[c for c in cl if 470<=s['timestamp']-c['timestamp']<=600]
            if not c: continue
            # another trigger in its own window
            c=c[-1]; h=[(e['targetID'],e.get('targetInstance')) for e in D if e['abilityGameID']==845 and abs(e['timestamp']-c['timestamp'])<=60]
            n=len(set(h)); b='1' if n<2 else '2-3' if n<4 else '4-6' if n<7 else '7+'
            g=(s['targetID'],s.get('targetInstance')); ct=(c.get('targetID'),c.get('targetInstance'))
            pm=[e for e in Cc if e['abilityGameID'] in(12294,7384,163201,281000,1464,1269383) and e['timestamp']<=c['timestamp'] and e.get('targetID',-1)>0]
            w='cast target' if g==ct else ('last single-target cast' if pm and g==(pm[-1]['targetID'],pm[-1].get('targetInstance')) else 'struck by the Cleave' if g in h else 'other')
            T[b][w]+=1; T[b]['cast has target' if (ct[0] or -1)>0 else 'cast without target']+=1
for b in sorted(T): print(b,dict(T[b]))
