from split import *
cache=M.WclCache(Path("/home/accoleon/wowmidnight-runtime/cache/warcraftlogs"))
for run in("24953478","23351536","23320902"):
    r=M.resolve_ref(run,cache); r=r[0] if isinstance(r,tuple) else r; R=refside(run)
    m=[x for x,s in R['members'].items() if s=="Druid-Guardian"]
    print(run,sorted(R['members'].values()),stack0(R['hits']))
    if not m: continue
    m=m[0]; B=[e for e in r.events("Buffs","Friendlies",-7,900) if e.get('targetID')==m and e['abilityGameID']==102558]; iv=[];on=None
    for e in B:
        t=r.fs(e['timestamp'])
        if e['type']=='applybuff': on=t
        elif e['type']=='removebuff' and on is not None: iv.append((on,t)); on=None
    H=[(r.fs(e['timestamp']),e.get('amount',0)+e.get('overheal',0),e['abilityGameID']) for e in r.events("Healing","Friendlies",-7,900) if e.get('sourceID')==m]
    L={k for t,a,k in H if nm(k,R['names'])=='Leech'}
    I=lambda t:any(a<=t<b for a,b in iv)
    for lab,f in(('in',I),('out',lambda t:not I(t))):
        d=sum(h[3] for h in R['hits'] if h[1]==m and f(h[0])); l=sum(a for t,a,k in H if k in L and f(t)); print('  Incarnation',lab,'leech raw/damage %.4f'%(l/max(d,1)),[round(b-a,1) for a,b in iv] if lab=='in' else '')
