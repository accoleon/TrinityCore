import sqlite3, json, sys, collections
def load(db, guids, level=6):
    c = sqlite3.connect(f"file:{db}?mode=ro", uri=True)
    q = "select id,t,guid,feature,type,payload,level from event where subsystem='Combat' and feature in ('rotation','damage','death') and type in ('engage','fight_end','taken','done','died','cast_verified','cast_unverified','cast_refused') and guid in (%s) order by id" % ",".join(map(str, guids))
    return [(i,t,g,f,ty,json.loads(p)) for i,t,g,f,ty,p,l in c.execute(q) if l == level]
def fights(rows):
    out, open_ = [], {}
    pending = collections.defaultdict(list)
    for r in rows:
        i,t,g,f,ty,p = r
        if ty == 'engage':
            open_[g] = {'g':g,'start':i,'rows':[], 'died':None}
        if g in open_:
            F = open_[g]; F['rows'].append(r)
            if ty == 'died': F['died'] = p
            if ty == 'fight_end':
                F['end']=p; F['end_id']=i; out.append(open_.pop(g))
        elif ty=='died' and out and out[-1]['g']==g and out[-1]['end']['result']=='died':
            pass
    return out
def describe(F, allrows, died_rows):
    src = {p.get('source_guid') for *_,f,ty,p in F['rows'] if ty=='taken'}
    src |= {p.get('target_guid') for *_,f,ty,p in F['rows'] if ty=='done'}
    src.discard(None)
    shared = any(ty=='done' and g!=F['g'] and p.get('target_guid') in src for i,t,g,f,ty,p in allrows)
    casts = collections.Counter((p.get('spell'),ty) for *_,f,ty,p in F['rows'] if ty.startswith('cast_'))
    d = None
    if F['end']['result']=='died':
        d = next((p for i,p,g in died_rows if g==F['g'] and i>=F['start']), None)
    n = len(src)
    if d: n = max(n, d.get('attackers',0))
    return dict(g=F['g'],start=F['start'],end=F['end_id'],n=n,shared=shared,res=F['end']['result'],hp=F['end']['hp_to'],
                mana=d and d['mana_before'],c17=casts[(17,'cast_verified')],u17=casts[(17,'cast_unverified')],c2061=casts[(2061,'cast_verified')],kills=F['end']['kills'],ms=F['end']['ms'])
def table(name, ds):
    print(f"== {name}: fights {len(ds)}")
    for k in (1,2,3):
        s=[d for d in ds if (min(d['n'],3)==k or (k==1 and d['n']==0))]
        if not s: print(f"  {k}{'+' if k==3 else ''}: 0"); continue
        w=[d for d in s if d['res']=='won']; D=[d for d in s if d['res']=='died']
        other=len(s)-len(w)-len(D)
        hp=sum(d['hp'] for d in s)/len(s)
        m=[d['mana'] for d in D if d['mana'] is not None]
        print(f"  {k}{'+' if k==3 else ''}: fights {len(s)} won {len(w)} died {len(D)} other {other} mean_end_hp {hp:.1f} won_end_hp {sum(d['hp'] for d in w)/max(1,len(w)):.1f} mana_at_death {[round(x,1) for x in m]} with17 {sum(1 for d in s if d['c17']+d['u17'])} with2061 {sum(1 for d in s if d['c2061'])}")
for name,db,gs in [('slice','/home/accoleon/wowmidnight/stacks/active/i1935/logs/worldserver/bots-events.sqlite',[95,96,97,98]),('live Kaisa','/home/accoleon/wowmidnight/logs/worldserver/bots-events.sqlite',[95])]:
    rows=load(db,gs); died=[(i,p,g) for i,t,g,f,ty,p in rows if ty=='died']
    ds=[describe(F,rows,died) for F in fights(rows)]
    solo=[d for d in ds if not d['shared']]
    print(name,'died rows',len(died),'shared fights',len(ds)-len(solo))
    table(name+' solo',solo); table(name+' shared',[d for d in ds if d['shared']])
    if name=='slice':
        print('solo 2+ with 17:',sum(1 for d in solo if d['n']>=2 and d['c17']+d['u17']),' verified only:',sum(1 for d in solo if d['n']>=2 and d['c17']))
        for d in ds:
            if d['res']!='won' or d['n']>=2: print('  ',d)
    cnt=collections.Counter((p.get('spell'),ty) for i,t,g,f,ty,p in rows if ty.startswith('cast_') and p.get('spell') in (17,2061,585)); print(sorted(cnt.items()))
    why=collections.Counter((p.get('spell'),ty,p.get('why') or p.get('reason') or p.get('result')) for i,t,g,f,ty,p in rows if ty in('cast_unverified','cast_refused') and p.get('spell') in (17,2061)); print(why)
    ab=[(p.get('absorbed',0),p.get('damage_mult')) for i,t,g,f,ty,p in rows if ty=='taken' and '17:' in (p.get('absorbs') or '')]
    if ab: print('17 absorbs: hits',len(ab),'unscaled',sum(a for a,m in ab),'effective hp',round(sum(a*m for a,m in ab),1))
    for i,p,g in died:
        if name=='slice': print('DIED',i,g,p['killer_name'],p['attackers'],p['mana_before'],p.get('step'),p.get('x'),p.get('y'))
