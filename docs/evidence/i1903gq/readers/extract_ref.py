import sys,pickle; sys.path.insert(0,'/home/accoleon/wowmidnight/stacks/active/i1903gq/tree/docs/evidence/i1903em/readers')
from lib import *
for sel,key in sorted(RUNS.items(),key=lambda x:-x[1]):
    try:
        r=ref(sel); act,ab=r.master(); pl=r.players(); own=r.owner()
        out=dict(sel=sel,key=key,players=pl,names={k:(v.get('name') if isinstance(v,dict) else v) for k,v in ab.items()})
        ent=lambda i: act.get(i,{}).get('gameID') or 0
        dd=list(r.events('DamageDone','Friendlies',check=False)); out['hoard']=min((r.fs(e['timestamp']) for e in dd if ent(e.get('targetID'))==241812),default=9e9)
        out['end']=max(r.fs(e['timestamp']) for e in dd); del dd
        P=set(pl); f=lambda e:{**e,'t':r.fs(e['timestamp'])}
        out['buffs']=[f(e) for e in r.events('Buffs','Friendlies',check=False) if e.get('absorb') is not None or e.get('abilityGameID') in (1307578,)]
        out['abs']=[f(e) for e in r.events('Healing','Friendlies',check=False) if e['type']=='absorbed' and e.get('targetID') in P]
        out['taken']=[f(e) for e in r.events('DamageTaken','Friendlies',check=False) if e['type']=='damage' and e.get('targetID') in P]
        out['casts']=[(r.fs(e['timestamp']),e['sourceID'],e['abilityGameID']) for e in r.events('Casts','Friendlies',check=False) if e['type']=='cast' and e.get('sourceID') in P]
        out['info']=[f(e) for e in r.events('CombatantInfo','Friendlies',check=False)]
    except Exception as e: print(sel,key,repr(e)[:200]); continue
    pickle.dump(out,open(f'/tmp/gq/ref-{key:02d}.pkl','wb')); print(sel,key,[p['spec'] for p in pl.values()],round(out['hoard']),round(out['end']),len(out['buffs']),len(out['abs']),flush=True)
