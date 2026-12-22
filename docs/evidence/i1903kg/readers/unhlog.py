"""unhlog.py: every Arms log: where an Unhinged Mortal Strike (within 3.3 s of a Bladestorm) goes while the target of the last single-target cast is struck by the Bladestorm: on it or another, by yards between warrior and target (events' positions), and by whether it was swung at within 1.8 s"""
from lib import *
import math
ST={12294,7384,163201,281000,1464}; G=Counter(); W=Counter()
for x in sorted(RUNS):
    try: r=ref(x); pl=r.players()
    except Exception: continue
    ca=defaultdict(list); hi=defaultdict(list)
    try:
        for e in r.events('Casts','Friendlies',check=False):
            if e['type']=='cast' and e.get('sourceID') in pl: ca[e['sourceID']].append((e['timestamp']/1000,e['abilityGameID'],(e.get('targetID'),e.get('targetInstance'))))
        A=[p for p,c in ca.items() if any(s==12294 for _,s,_ in c)]
        if not A: continue
        for e in r.events('DamageDone','Friendlies',check=False):
            if e['type']=='damage' and e.get('sourceID') in A and not e.get('tick'): hi[e['sourceID']].append((e['timestamp']/1000,e['abilityGameID'],(e.get('targetID'),e.get('targetInstance'))))
    except BaseException as q: continue
    for p in A:
        b=[]
        for t,s,_ in ca[p]:
            if s in(227847,446035) and (not b or t-b[-1]>1): b.append(t)
        for u in b:
            l=[y for t,s,y in ca[p] if t<u and u-t<6 and s in ST]
            if not l: continue
            w=[h for h in hi[p] if u-2<h[0]<u+5.5]
            for t,s,y in w:
                if s==12294 and 0<t-u<3.3 and any(g[2]==l[-1] and g[1]==50622 and abs(g[0]-t)<.5 for g in w):
                    W[any(g[2]==l[-1] and g[1] in(0,1) and abs(g[0]-t)<1.8 for g in w), y==l[-1]]+=1
print('target struck by the Bladestorm; (swung at it, Mortal Strike on it): count',dict(W))
