from lib import *
for x in RUNS:
    try: r=ref(x); ev=[e for e in r.events('Buffs','Friendlies',check=False) if e.get('abilityGameID') in(1295132,1295147)]
    except Exception: continue
    by=defaultdict(list)
    for e in ev: by[e['targetID']].append(e)
    dl=Counter(); gap=Counter()
    for t,L in by.items():
        L.sort(key=lambda e:e['timestamp'])
        for i,e in enumerate(L):
            if e['abilityGameID']==1295132 and e['type']=='applybuff':
                s=[(round((f['timestamp']-e['timestamp'])/1000),f.get('stack',1)) for f in L if f['abilityGameID']==1295147 and f['type'] in('applybuff','applybuffstack') and 0<=f['timestamp']-e['timestamp']<=31000]
                dl[tuple(s)]+=1
    print(x,RUNS[x],r.label,dl)
