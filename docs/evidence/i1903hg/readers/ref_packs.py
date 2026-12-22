import json,glob,collections,statistics,sys
N={241869:'Avatar',241872:'Mauler',241874:'Frostfang',241876:'Revenant',241911:'Rumbler',250478:'WSquall',246591:'Tomb',241808:'Matriarch',241809:'Yearling',241813:'Gatherer',241814:'Tender',241816:'Striker',245752:'Striker',245567:'Effigy',241811:'Spirit'}
for f in sorted(glob.glob('../ref/ref_*.json')):
    d=json.load(open(f)); act={a['id']:a for a in d['actors']}; t0=d['t0']; ab={a['gameID']:a['name'] for a in d['abilities']}
    pl={a['id'] for a in d['actors'] if a['type']=='Player'}
    ev=sorted(d['events'],key=lambda e:e['timestamp'])
    print(f"##### +{d['level']} {d['report']} window {d['len']:.0f} s")
    U={}
    for e in ev:
        if e['dt']=='DamageDoneF':
            a=act.get(e['targetID']); 
            if not a or a['type']!='NPC': continue
            k=(a['gameID'],e.get('targetInstance',1)); t=(e['timestamp']-t0)/1000
            u=U.setdefault(k,dict(f=t,l=t,p=None,dead=False)); u['l']=t
            if e.get('x') is not None and u['p'] is None and e.get('resourceActor')==2: u['p']=(e['x']/100,e['y']/100)
            if e.get('overkill'): u['dead']=True
    for e in ev:
        if e['dt']=='DeathsE' and e['type']=='death':
            a=act.get(e['targetID']); k=(a['gameID'],e.get('targetInstance',1)) if a else None
            if k in U: U[k]['dead']=True
    L=sorted((u['f'],u['l'],k,u) for k,u in U.items() if k[0]!=246591)
    G=[]
    for x in L:
        if G and x[0]-max(y[0] for y in G[-1])<12: G[-1].append(x)
        else: G.append([x])
    for g in G:
        c=collections.Counter(N.get(x[2][0],str(x[2][0])+' '+(next((a['name'] for a in d['actors'] if a.get('gameID')==x[2][0]),''))) for x in g)
        print(f"  {g[0][0]:5.0f}-{max(x[1] for x in g):4.0f} s ({max(x[1] for x in g)-g[0][0]:3.0f}) {sum(c.values()):2d}: {dict(c)}"+' first hits at '+' '.join(f"{N.get(x[2][0],x[2][0])[:3]}@{x[0]:.0f}-{x[1]:.0f}" for x in g if x[2][0] in(241869,241872,241876,241911,250478)))
