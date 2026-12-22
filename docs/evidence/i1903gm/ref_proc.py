"""Do the item area procs of the references ever start a creature's fight, and do they hit creatures before anyone else has? Counts hits per spell, hits on a creature within 1 s of its first event, and first events."""
from reflib import *
import sys
W={1310209:'Void Eruption',1310088:'Acidbrood Scourge',1286970:'Rune of Unleashed Fire'}
T=defaultdict(Counter)
for x,lv in sorted(RUNS.items(),key=lambda k:-k[1]):
    r=ref(x);act,ab=r.master();pl=r.players()
    de=r.events("DamageTaken","Enemies",check=False);df=r.events("DamageTaken","Friendlies",check=False);ca=r.events("Casts","Enemies",check=False)
    first={}
    for e in sorted(de+ca+df,key=lambda e:e['timestamp']):
        en=act.get(e.get('targetID'),{}).get('gameID')
        for k in ((e.get('targetID'),e.get('targetInstance') or 1),(e.get('sourceID'),e.get('sourceInstance') or 1)):
            if k[0] in pl or not act.get(k[0],{}).get('gameID'): continue
            if k not in first: first[k]=(e['timestamp'],e.get('abilityGameID'))
    by=defaultdict(list)
    for e in de:
        a=e.get('abilityGameID')
        if a in W:
            k=(e['targetID'],e.get('targetInstance') or 1);T[W[a]]['hits']+=1;T[W[a]]['runs:'+x]=1
            by[(a,e['timestamp']//60,e.get('sourceID'))].append(k)
            if first[k][0]==e['timestamp'] and first[k][1]==a: T[W[a]]['first event of the creature']+=1; print(x,lv,W[a],act[k[0]].get('name'),round(r.fs(e['timestamp']),1))
    for (a,*_),v in by.items(): T[W[a]]['procs']+=1
for k,v in T.items(): print(k,{q:n for q,n in v.items() if not q.startswith('runs')},'runs',sum(q.startswith('runs') for q in v))
