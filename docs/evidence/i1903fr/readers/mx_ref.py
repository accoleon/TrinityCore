import sys; sys.path.insert(0,'/tmp/i1903fd')
from norm import *
for c,n in REFS:
    o=json.load(open(f'{S}ref-{c}.json')); T=o['tank'][0]; N={int(k):v[0] for k,v in o['ab'].items()}
    R=collections.defaultdict(collections.Counter); base=None
    for e in o['dt']:
        if e.get('targetID')!=T or not e.get('maxHitPoints'): continue
        b=set((e.get('buffs') or '').split('.')); R[(e['maxHitPoints'],'120954' in b)][tuple(sorted(x for x in b if x in('97463','1231213','1238801','120954')))]+=1
    print(n,c)
    for (m,fb),v in sorted(R.items(),key=lambda x:-sum(x[1].values()))[:14]: print('  ',m,fb,dict(v))
    print('  casts of 97462',[ (round((e['timestamp']-o['meta']['startTime'])/1000)) for e in o['cs'] if e['abilityGameID']==97462])
