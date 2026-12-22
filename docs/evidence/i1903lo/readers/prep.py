exec(open('ref20.py').read().split("A=float")[0])
O=C.defaultdict(list); src=None
for ref in (r,):
    cand=C.Counter()
    ev=[e for e in ref.events('Casts','Friendlies',0,1650) if e['type']=='cast' and e['abilityGameID'] in(1277933,51690,13750)]
    for e in ev: O[e['abilityGameID']].append(round(ref.fs(e['timestamp']),1))
    print({ {1277933:'Preparation',51690:'Killing Spree',13750:'Adrenaline Rush'}[k]:v for k,v in O.items()})
