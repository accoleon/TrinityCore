"""ks.py: Killing Spree strikes a cast by combo points, every log"""
from lib import *
Z=defaultdict(list); names=defaultdict(int)
for x in RUNS:
    try: r=ref(x); pl=r.players()
    except Exception: continue
    ab={a['gameID']:a['name'] for a in getattr(r,'abil',[]) } if isinstance(getattr(r,'abil',None),list) else {}
    ca=[e for e in r.events('Casts','Friendlies',check=False) if e['type']=='cast' and e['abilityGameID'] in (51690,) and e.get('sourceID') in pl]
    if not ca: continue
    D=[e for e in r.events('DamageTaken','Enemies',check=False) if e.get('sourceID') in {c['sourceID'] for c in ca} and e['type']=='damage' and e['abilityGameID'] in (57841,57842,424564,424565,1236738)]
    for c in ca:
        cp=[q.get('amount') for q in c.get('classResources',[]) if q.get('type')==4]; 
        H=[e['timestamp']-c['timestamp'] for e in D if e['sourceID']==c['sourceID'] and 0<=e['timestamp']-c['timestamp']<=4500]
        G=defaultdict(int)
        for e in D:
            if e['sourceID']==c['sourceID'] and 0<=e['timestamp']-c['timestamp']<=4500: G[e['abilityGameID']]+=1
        Z[str(x)[:14],str(cp or c.get('classResources'))[:60]].append((sorted(G.items()),max(H) if H else None))
for k,v in sorted(Z.items()): print(k,len(v),v[:4])
print('--')
for k,v in Z.items():
    q=defaultdict(int)
    for g,m in v: q[tuple(b for a,b in g)]+=1
    print(k,dict(q))
