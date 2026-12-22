import sys,json,collections,statistics as st
sys.path.insert(0,'/home/accoleon/wowmidnight/tools/lib'); import wcl
w=wcl.GuardedWcl('/home/accoleon/wowmidnight-runtime/cache/warcraftlogs')
SP={71:'Arms',72:'Fury',260:'Outlaw',261:'Sub',259:'Assa',262:'Ele',264:'RestoSh',263:'Enh',70:'Ret',65:'HolyP',66:'ProtP',103:'Feral',104:'Guardian',105:'RestoD',102:'Bal',268:'Brew',250:'Blood',256:'Disc',257:'HolyPr',258:'Shadow',577:'Havoc',581:'Veng',1480:'Devourer',73:'ProtW'}
rows=[]; ticks=collections.defaultdict(list); absb={1:collections.Counter(),2:collections.Counter()}; nn=collections.Counter()
bufc={1:collections.defaultdict(collections.Counter),2:collections.defaultdict(collections.Counter)}; heal=collections.Counter()
for k in json.load(open('rb.json'))['kills']:
    code,f=k['report'],int(k['fight'])
    start=wcl.boss_window(w,code,f,wcl.boss_of(3207)[0])[0]
    r=w.query('{ reportData { report(code: "%s") { fights(fightIDs: [%d]) { startTime endTime } masterData { actors { id name type subType } abilities { gameID name } } } } }'%(code,f))['reportData']['report']
    ab={a['gameID']:a['name'] for a in r['masterData']['abilities']}; ac={a['id']:a for a in r['masterData']['actors']}
    info=w.query('{ reportData { report(code: "%s") { events(dataType: CombatantInfo, fightIDs: [%d], limit: 100) { data } } } }'%(code,f))['reportData']['report']['events']['data']
    sp={c['sourceID']:SP.get(c.get('specID'),c.get('specID')) for c in info}
    casts=[c['t_s']*1000+start for c in k['events'] if c['type']=='cast' and c['ability']==1234681][:2]
    ev,at=[],start
    q='{ reportData { report(code: "%s") { events(dataType: DamageTaken, hostilityType: Friendlies, fightIDs: [%d], startTime: %d, endTime: %d, includeResources: true, limit: 10000) { data nextPageTimestamp } } } }'
    while at:
        p=w.query(q%(code,f,at,start+100000))['reportData']['report']['events']; ev+=p['data']; at=p['nextPageTimestamp']
    for n,c in enumerate(casts,1):
        h=w.query('{ reportData { report(code: "%s") { events(dataType: Healing, hostilityType: Friendlies, fightIDs: [%d], startTime: %d, endTime: %d, limit: 10000) { data } } } }'%(code,f,int(c)-300,int(c)+11000))['reportData']['report']['events']['data']
        for x in h:
            t=x.get('targetID')
            if x['type']=='absorbed' and abs(x['timestamp']-c)<400 and x.get('extraAbilityGameID')==1234681:
                absb[n][(ab.get(x['abilityGameID']),ac.get(x.get('sourceID'),{}).get('subType'))]+=x['amount']
            if x['type']=='heal' and x['timestamp']>c and sp.get(t) not in('Guardian','Brew','Blood','Veng','ProtP','ProtW') and ac.get(t,{}).get('type')=='Player': heal[(n,ab.get(x['abilityGameID']))]+=x.get('amount',0)
        for x in ev:
            if x.get('abilityGameID')!=1234681 or x['type']!='damage': continue
            s=sp.get(x['targetID']); d=x['timestamp']-c
            if abs(d)<350:
                nn[(n,s)]+=1
                rows.append((n,s,code[:6],x.get('unmitigatedAmount'),x['amount']+(x.get('absorbed')or 0),x.get('absorbed')or 0))
                for b in (x.get('buffs')or'').split('.'):
                    if b: bufc[n][s][ab.get(int(b),b)]+=1
            elif 350<d<11000: ticks[(n,s)].append((x.get('unmitigatedAmount',0),x['amount']+(x.get('absorbed')or 0),x.get('absorbed')or 0))
for n in(1,2):
    print('== bellow',n,'absorbs total by source (10 kills), k:'); [print('   ',round(v/1e3),a) for a,v in absb[n].most_common(14)]
    for (m,s),c in sorted(nn.items(),key=str):
        if m!=n: continue
        r=[x for x in rows if x[0]==n and x[1]==s]; t=ticks[(n,s)]
        print(f"{s} n{c} hit after {st.median(x[4] for x in r)/1e3:.0f}k ({min(x[4] for x in r)/1e3:.0f}-{max(x[4] for x in r)/1e3:.0f}) mit {100*st.median(1-x[4]/x[3] for x in r):.0f}% abs {st.mean(x[5] for x in r)/1e3:.0f}k | ticks n{len(t)/c:.1f} unmit {st.median([x[0] for x in t] or [0])/1e3:.0f}k after {st.median([x[1] for x in t] or [0])/1e3:.0f}k abs {st.mean([x[2] for x in t] or [0])/1e3:.0f}k")
        print('      ',[f'{b}:{q}' for b,q in bufc[n][s].most_common(60) if any(z in str(b) for z in ('Feint','Shift','Barkskin','Instinct','Sword','Rally','Link','Shield','Wall','Totem','Ward','Pain','Protection','Aura','Devotion','Bulwark','Elusive','Cloak','Evasion','Absor','Skin','Blessing','Defensive','Fortitude','Zephyr','Reflection','Ancestral','Earth','Harmony','Barrier','Life','Vigor','Stoneform','Mark','Spirit','Victory','Ignore'))][:26])
    print('heal after bellow by spell, k per kill:',[(a[1],round(v/1e4)) for a,v in heal.most_common(60) if a[0]==n][:14])
print(w.points_line())
