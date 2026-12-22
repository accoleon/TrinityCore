# references: Pulverize hits by member role, tomb volleys and the second at which each member is free (last 1241464 tick), tank first
import json,collections
R='/home/accoleon/wowmidnight-runtime/evidence/i1903hg/work/ref/ref_%d.json'
tot=collections.Counter()
for k in (19,21,22,23,24,25):
    d=json.load(open(R%k)); A={a['id']:a for a in d['actors']} if isinstance(d['actors'],list) else d['actors']
    ev=d['events']; ev=ev if isinstance(ev,list) else sum(ev.values(),[])
    def nm(i):
        a=A.get(i) or A.get(str(i)) or {}; return a.get('subType') or a.get('name') or str(i)
    h=[e for e in ev if (e.get('abilityGameID')==1240280) and e.get('type')=='damage']
    aur=[e for e in ev if (e.get('abilityGameID')==1240280) and 'debuff' in e.get('type','')]
    print(k,'hits',len(h),collections.Counter(nm(e['targetID']) for e in h),'types',dict(collections.Counter(e['type'] for e in ev if e.get('abilityGameID')==1240280)))
print('melee taken by member (the tank takes the most):')
for k in (19,21,22,23,24,25):
    d=json.load(open(R%k)); A={a['id']:a for a in d['actors']} if isinstance(d['actors'],list) else d['actors']
    ev=d['events']; ev=ev if isinstance(ev,list) else sum(ev.values(),[])
    c=collections.Counter(e.get('targetID') for e in ev if e.get('type')=='damage' and e.get('abilityGameID')==1)
    h=[e['targetID'] for e in ev if e.get('type')=='damage' and e.get('abilityGameID')==1240280]
    print(k,[((A.get(i) or A.get(str(i)) or {}).get('subType'),i,n) for i,n in c.most_common(3)],'Pulverize hit ids',h)
