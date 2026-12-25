import sys,collections,sqlite3,statistics as st
src=open('/tmp/nh/logs.py').read().split('def log(r)')[0]; exec(src)
for r in ('24953478','23351536','24460440','23320902','27677950'):
    x=ref(r); act,ab=x.master()[:2]
    f=lambda e:x.fs(e['timestamp'])
    C=x.events('Casts','Friendlies',0,260,check=False)
    n=collections.defaultdict(lambda:collections.defaultdict(list))
    P={}
    for ro in ('tank','healer','heal','dps','melee','ranged'):
        try:
            for a in x.by_role(ro): P[a]=ro
        except Exception: pass
    D={45438,235450,342245,342246,19236,17,1246768,55342,414658,53480,264735,186265,109304,5384,34477,1966,31224,5277,118038,104773,108416,108271,498,642,633,6262,586,185311,12975,23920,383762,47788,1022,6940,64843,200183,1253593,2050,212084,98008,108280,114052,79206,31821,31884,216331,10060,1244092,47536,15286,184364,366155,108270}
    for e in C:
        if e['type']=='cast' and e.get('sourceID') in P and P[e['sourceID']]!='tank' and (e['abilityGameID'] in D or 'otion' in str(ab.get(e['abilityGameID'])) or 'ealth' in str(ab.get(e['abilityGameID'])) or 'Drink' in str(ab.get(e['abilityGameID']))): n[e['sourceID']][e['abilityGameID']].append(round(f(e)))
    print('LOG',r)
    for a in P:
        if P[a]=='tank': continue
        A=act.get(a,{}); print('  ',P[a],A.get('subType') if isinstance(A,dict) else A,' '.join(f"{ab.get(s,s)}{s}:{v}" for s,v in n[a].items()))
