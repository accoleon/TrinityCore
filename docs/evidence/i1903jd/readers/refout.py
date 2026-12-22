import sys,collections as C,statistics as S
sys.path.insert(0,'/home/accoleon/wowmidnight/stacks/active/i1903jd/tree/docs/evidence/i1903dv')
from ref_geometry import Run,dist
for n in (14,15,16,17,18,19,20,21,22,23,24,25):
    r=Run(f'/home/accoleon/wowmidnight-runtime/evidence/i1903dv/pos/pos_{n}.json')
    print('+',n)
    H=C.defaultdict(list)
    for e in r.ev:
        if e['dt']=='DamageTakenF' and e['type']=='damage' and e.get('abilityGameID') in (1297749,1263590,1263597) and 0<=r.t(e)<=r.len:
            H[(e['abilityGameID'],r.n(e['targetID']))].append((r.t(e),round((e.get('amount',0)+e.get('absorbed',0))/1e3),round((e.get('unmitigatedAmount') or 0)/1e3),round(100*(e.get('amount',0)+e.get('absorbed',0))/(e.get('maxHitPoints') or 1e9))))
    for k,v in sorted(H.items()): print('  ',k,v[:14])
