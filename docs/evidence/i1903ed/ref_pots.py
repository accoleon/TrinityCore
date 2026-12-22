import sys; sys.path.insert(0,'/tmp/ed')
from refs import load; import ref_lust as R, collections
mpc=load(); C=mpc.WclCache(mpc.runtime_root()/'cache'/'warcraftlogs')
for sel in R.FIGHTS:
    ref=mpc.resolve_ref(sel,C); pl=ref.players(); _,ab=ref.master()
    casts=[e for e in ref.events('Casts','Friendlies',check=False,extra_ok=True) if e['type']=='cast' and e.get('sourceID') in pl]
    L=[round(ref.fs(e['timestamp'])) for e in casts if e.get('abilityGameID') in R.LUST]
    P=collections.defaultdict(list)
    for e in casts:
        n=str(ab.get(e['abilityGameID']))
        if n in("Light's Potential",'Potion of Recklessness','Liquid Luster'): P[e['sourceID']].append(round(ref.fs(e['timestamp'])))
    print(sel,'+%s'%ref.record.get('mythic_level') if ref.record else '', 'lust',sorted(set(L)),{pl[k]['spec'].split('-')[1]:v for k,v in P.items()})
