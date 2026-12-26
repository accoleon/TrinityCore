"""procs.py LOG...: does a cast that deals no damage itself (Wind Shear 57994, Kick 1766, Pummel 6552, Mind Freeze 47528, Rebuke 96231, Counterspell 2139) set off its caster's item strikes on
the creature it hits? For each: casts at a creature its caster struck with nothing else within 0.15 s, and how many of them carry a strike of the runes and armor procs in that time; beside it the
same count 1.0 s earlier (chance)."""
import os,sys
sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
from track import *
from collections import Counter,defaultdict
KICK={57994,1766,6552,47528,96231,2139,183752,116705,106839,147362,49576,355}
PROC={1286970:'Unleashed Fire',1287663:'Unleashed Fire dot?',1310088:'Acidbrood',1310209:'Void Eruption',1306639:'Venomfang',1287955:'Void-Tainted'}
N=Counter()
for rid in sys.argv[1:]:
    try: r=ref(rid); act,sp=r.master(); pl=r.players(); dd=list(r.events('DamageDone','Friendlies',check=False)); ca=list(r.events('Casts','Friendlies',check=False))
    except Exception as e: print(rid,'ERR',str(e)[:80]); continue
    by=defaultdict(list)
    for e in dd:
        if e.get('sourceID') in pl and not e.get('tick'): by[e['sourceID']].append((e['timestamp'],e.get('abilityGameID'),(e.get('targetID'),e.get('targetInstance',0))))
    has={w:{a for _,a,_ in v} for w,v in by.items()}
    for e in ca:
        a=e.get('abilityGameID'); w=e.get('sourceID')
        if e['type']!='cast' or a not in KICK or w not in pl: continue
        if not has.get(w,set())&{1286970,1310088,1310209}: continue
        t=e['timestamp']
        for nm,o in(('kick',0),('1 s before',-1000)):
            win=[x for x in by[w] if t+o-20<=x[0]<=t+o+150]
            if any(x[1] not in PROC for x in win): continue
            N[a,nm,'n']+=1
            for q in {x[1] for x in win}: N[a,nm,PROC[q]]+=1
for (a,nm,q),v in sorted(N.items(),key=str): print(a,nm,q,v)
