import pickle,collections,glob
for f in sorted(glob.glob('/tmp/gq/ref-*.pkl'),reverse=True):
    d=pickle.load(open(f,'rb')); pl=d['players']; k=d['key']
    if k<13: continue
    for e in d['info']:
        for it in e['gear']:
            if it['id']==270162: print(k,'carrier',pl[e['sourceID']]['spec'],it['itemLevel'],it.get('bonusIDs'),{s:e.get(s) for s in ('versatilityHealingDone','masteryRating','mastery','critSpell','hasteSpell','intellect','stamina')})
    u=[round(t) for t,s,a in d['casts'] if a==1291894]
    ap=[e for e in d['buffs'] if e['abilityGameID']==1307578]
    if not ap: continue
    print('  uses',u,'hoard',round(d['hoard']),'end',round(d['end']))
    op={}
    ab=collections.defaultdict(list)
    for e in d['abs']:
        if e['abilityGameID']==1307578: ab[e['targetID']].append((e['t'],e['amount']))
    for e in ap:
        if e['t']>400 : continue
        g=e['targetID']
        if e['type']!='removebuff':
            print('  ',round(e['t'],2),e['type'],pl[g]['spec'],e.get('absorb'))
            op.setdefault(g,(e['t'],e.get('absorb')))
        elif g in op:
            t,a=op.pop(g); print('       end',pl[g]['spec'],'lived',round(e['t']-t,1),'left',e.get('absorb'),'of',a,'events',sum(x for y,x in ab[g] if t-.6<=y<=e['t']+.1))
