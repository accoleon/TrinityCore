"""swlog.py: every Arms log: Mortal Strike hits in the same 60 ms on two enemies (Sweeping Strikes 260708 copies) with the buff up: pressed Mortal Strikes against Unhinged's (within 3.3 s of a Bladestorm; none pressed there), and the other abilities it copies"""
from lib import *
AB={12294:'Mortal Strike',7384:'Overpower',260798:'Execute',1464:'Slam',1269383:'Heroic Strike',845:'Cleave',445579:"Slayer's Strike"}
N=defaultdict(lambda:[0,0])
for x in sorted(RUNS):
    try: r=ref(x); pl=r.players()
    except Exception: continue
    ca=defaultdict(list); hi=defaultdict(list); au=defaultdict(list)
    try:
        for e in r.events('Casts','Friendlies',check=False):
            if e['type']=='cast' and e.get('sourceID') in pl: ca[e['sourceID']].append((e['timestamp']/1000,e['abilityGameID']))
        A=[p for p,c in ca.items() if any(s==12294 for _,s in c)]
        if not A: continue
        for e in r.events('Buffs','Friendlies',check=False):
            if e.get('abilityGameID')==260708 and e.get('targetID') in A and e['type'] in('applybuff','removebuff'): au[e['targetID']].append((e['timestamp']/1000,e['type']=='applybuff'))
        for e in r.events('DamageDone','Friendlies',check=False):
            if e['type']=='damage' and e.get('sourceID') in A and e['abilityGameID'] in AB and not e.get('tick'): hi[e['sourceID']].append((e['timestamp']/1000,e['abilityGameID'],(e.get('targetID'),e.get('targetInstance'))))
    except BaseException: continue
    for p in A:
        b=[t for t,s in ca[p] if s in(227847,446035)]; S=sorted(au[p])
        def up(t):
            z=[u for v,u in S if v<=t-.02]; return bool(z and z[-1])
        H=sorted(hi[p]); done=set()
        for t,s,y in H:
            if s==845 or not up(t) or any(k==s and abs(t-q)<.06 for k,q in done): continue
            done.add((s,t)); done={d for d in done if t-d[1]<1}
            n=len({z for q,k,z in H if k==s and 0<=q-t<.06})
            k=AB[s]+(' (Bladestorm)' if any(0<t-u<3.3 for u in b) else ''); N[k][0]+=1; N[k][1]+=n>1
for k,(n,m) in sorted(N.items()): print(f'{k}: {n} with Sweeping Strikes up, {m} on two enemies ({100*m/n:.0f} %)')
