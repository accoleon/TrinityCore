import sys; sys.path.insert(0,'/tmp/i1903en'); import refs,collections
for i in ('26582959','27596246','27700909','24884139','26135323','27351116'):
    R=refs.get(i); pl=R.players(); ab=R.master()[1]; hp={}
    out=collections.defaultdict(list); pos=R.positions()
    for e in R.events('Casts',check=False):
        n=ab.get(e['abilityGameID'],'') or ''
        if e['type']=='cast' and e['sourceID'] in pl and ('Health Potion' in n or 'Healing Potion' in n or 'Healthstone' in n or 'Potion' in n or e['abilityGameID']==108271):
            t=R.fs(e['timestamp']); 
            prev=[p for p in pos.get(f"{e['sourceID']}.0",[]) if t-2.5<=p[0]<t-0.01 and p[5]]
            out[(pl[e['sourceID']]['spec'].split('-')[1],n,e['abilityGameID'])].append((round(t),round(100*prev[-1][4]/prev[-1][5]) if prev else None, round(100*min(p[4]/p[5] for p in prev)) if prev else None))
    print('==',i,R.record.get('mythic_level')); 
    for k,v in out.items(): print('  ',k,v)
