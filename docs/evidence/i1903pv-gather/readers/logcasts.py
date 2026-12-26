from lib import *
r=ref(); pl=r.players(); act,ab=r.master()
nm=lambda q:(lambda v:v.get('name') if isinstance(v,dict) else v)(ab.get(q)) or str(q)
own={a:v['petOwner'] for a,v in act.items() if isinstance(v,dict) and v.get('petOwner')}
rows=C.defaultdict(list)
for dt in ('Casts',):
    for e in r.events(dt,'Friendlies',check=False):
        t=r.fs(e['timestamp']); g=e.get('sourceID')
        if g in pl and -30<=t<62:
            tn=act.get(e.get('targetID')); tn=tn.get('name') if isinstance(tn,dict) else tn
            rows[pl[g]['spec']].append((round(t,1),('*' if e['type']=='begincast' else '')+nm(e['abilityGameID']),str(tn or '')[:12]+('' if not e.get('targetInstance') else '#%d'%e['targetInstance'])))
for s,v in rows.items():
    print('==',s); print(' | '.join(f'{t} {n}>{x}' for t,n,x in v))
