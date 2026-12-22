"""prim.py: for area abilities: base hit (crit halved) on the cast's own target over the median of the others in the same cast, by enemies struck; every log"""
from lib import *
import statistics as st
NAMES={'Keg Smash':121253,'Breath of Fire':115181,'Cleave':845,'Dreadnaught':315961,'Swipe':106785,'Blade Rush':271881,'Reap the Storm':446005,'Concussive Slam':None,'Rampant Ferocity':391710,'Primal Wrath':285381}
want=set(v for v in NAMES.values() if v); Z=defaultdict(list)
for x in RUNS:
    try: r=ref(x); pl=r.players()
    except Exception: continue
    G=defaultdict(dict)
    prim={}
    ca=[e for e in r.events('Casts','Friendlies',check=False) if e['type']=='cast' and e.get('sourceID') in pl]
    for e in r.events('DamageTaken','Enemies',check=False):
        if e.get('sourceID') in pl and e['abilityGameID'] in want and e['type']=='damage' and not e.get('tick') and e.get('unmitigatedAmount'):
            G[e['sourceID'],e['abilityGameID'],e['timestamp']//60][(e['targetID'],e.get('targetInstance',0))]=e['unmitigatedAmount']
    by=defaultdict(list)
    for c in ca:
        if c.get('targetID',-1)>0: by[c['sourceID'],c['abilityGameID']].append((c['timestamp'],(c['targetID'],c.get('targetInstance',0))))
    for (s,a,t),h in G.items():
        if len(h)<3: continue
        q=[c for c in by.get((s,a),[]) if -700<=t*60-c[0]+60<=1200] 
        if not q: continue
        g=q[-1][1]
        if g not in h: continue
        o=[v for k,v in h.items() if k!=g]; Z[a,'3-5' if len(h)<6 else '6-9' if len(h)<10 else '10+'].append(h[g]/st.median(o))
for k,v in sorted(Z.items()): print({b:a for a,b in NAMES.items()}[k[0]],k[1],len(v),'median',round(st.median(v),2),'quartiles',[round(x,2) for x in st.quantiles(v,n=4)] if len(v)>1 else '')
