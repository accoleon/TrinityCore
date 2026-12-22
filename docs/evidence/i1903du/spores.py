import sys,json,collections,sqlite3,statistics as st
sys.path.insert(0,'/home/accoleon/wowmidnight/tools/lib'); import wcl
def show(tag,win,n,ap):
    print(f'## {tag}: damage (health lost + absorbed) per member but the tank, k, by window; {n} member-pulls')
    for w in win: print('  ',w,{k:round(v/n/1e3) for k,v in win[w].most_common(7)})
    print('   Toxic Spores applications per pull (all members) in 28-61 s:',round(ap[0]/ap[1],1),'| members but the tank with a Toxic Spores tick in the bleed:',f"{ap[2]}/{n}", '| tick after mitigation, median k',round(st.median(ap[3] or [0])/1e3),'| ticks per member-pull 28-61 s',round(len(ap[3])/n,1))
W={'20 s before':(-20,-.4),'hit':(-.4,.4),'bleed 0.4-10.5 s':(.4,10.5)}
win={w:collections.Counter() for w in W}; n=0; ap=[0,0,0,[]]
w=wcl.GuardedWcl('/home/accoleon/wowmidnight-runtime/cache/warcraftlogs'); T={104,268,73,66,250,581}
for k in json.load(open('rb.json'))['kills']:
    code,f=k['report'],int(k['fight']); start=wcl.boss_window(w,code,f,wcl.boss_of(3207)[0])[0]
    r=w.query('{ reportData { report(code: "%s") { fights(fightIDs: [%d]) { startTime endTime } masterData { actors { id name type subType } abilities { gameID name } } } } }'%(code,f))['reportData']['report']
    ab={a['gameID']:a['name'] for a in r['masterData']['abilities']}; ac={a['id']:a for a in r['masterData']['actors']}
    sp={c['sourceID']:c.get('specID') for c in w.query('{ reportData { report(code: "%s") { events(dataType: CombatantInfo, fightIDs: [%d], limit: 100) { data } } } }'%(code,f))['reportData']['report']['events']['data']}
    ev,at=[],start
    q='{ reportData { report(code: "%s") { events(dataType: DamageTaken, hostilityType: Friendlies, fightIDs: [%d], startTime: %d, endTime: %d, includeResources: true, limit: 10000) { data nextPageTimestamp } } } }'
    while at:
        p=w.query(q%(code,f,at,start+100000))['reportData']['report']['events']; ev+=p['data']; at=p['nextPageTimestamp']
    b=[c['t_s'] for c in k['events'] if c['type']=='cast' and c['ability']==1234681][1]
    deb=w.query('{ reportData { report(code: "%s") { events(dataType: Debuffs, hostilityType: Friendlies, abilityID: 1234846, fightIDs: [%d], startTime: %d, endTime: %d, limit: 2000) { data } } } }'%(code,f,start,start+100000))['reportData']['report']['events']['data']
    ap[1]+=1; ap[0]+=sum(x['type'] in('applydebuff','applydebuffstack','refreshdebuff') and 28<=(x['timestamp']-start)/1e3<=61 for x in deb)
    ms=[a for a,s in sp.items() if s not in T]; n+=len(ms); inb=set()
    for x in ev:
        t=(x['timestamp']-start)/1e3-b; g=x.get('targetID')
        if x['type']!='damage' or g not in ms: continue
        amt=x['amount']+(x.get('absorbed')or 0); nmx=ab.get(x['abilityGameID'])
        for a,(lo,hi) in W.items():
            if lo<=t<hi: win[a][nmx]+=amt
        if x['abilityGameID']==1234846 and 28<=t+b<=61:
            ap[3].append(amt)
            if .4<=t<10.5: inb.add(g)
    ap[2]+=len(inb)
show('reference +24',win,n,ap)
NAM={1234846:'Toxic Spores',1234681:'Ravenous Bellow',1234734:'Spoiled Supplies',1245593:'Putrid Burst',1234021:'Earthshatter Slam',0:'Melee'}
win={x:collections.Counter() for x in W}; n=0; ap=[0,0,0,[]]; seen=set()
c=sqlite3.connect('file:dj5.db?mode=ro',uri=True); nm=dict(c.execute('select guid,name from bot'))
for run in(8,9):
  for e,o,en in c.execute('select id,opened_ms,ended_ms from encounter where run_id=? and encounter_id=3207 order by opened_ms',(run,)).fetchall():
    pl={g:s for g,s in c.execute('select guid,spec from encounter_player where encounter=?',(e,))}; p=(run,nm[next(iter(pl))][-2:])
    if p in seen: continue
    seen.add(p); q=','.join(map(str,pl)); ap[1]+=1; inb=set()
    ev=[(g,(t-o)/1e3,json.loads(x)) for g,t,x in c.execute(f"select guid,t,payload from event where run_id=? and guid in({q}) and t between ? and ? and type='taken' order by t",(run,o,o+100000))]
    B=[t for g,t,x in ev if x.get('spell')==1234681 and x['kind']=='spell' and t>30]
    if not B: continue
    b=B[0]; al={g for g,t,x in ev if x.get('spell')==1234681 and x['kind']=='spell' and abs(t-b)<.4 and pl[g]!=268}; n+=len(al); last={}
    for g,t,x in ev:
        if g not in al: continue
        amt=x.get('health_removed',0)+x['absorbed']; s=x.get('spell')
        for a,(lo,hi) in W.items():
            if lo<=t-b<hi: win[a][NAM.get(s,s)]+=amt
        if s==1234846 and 28<=t<=61:
            ap[3].append(x['original'] or amt)
            if g not in last or t-last[g]>3: ap[0]+=1
            last[g]=t
            if .4<=t-b<10.5: inb.add(g)
    ap[2]+=len(inb)
show('ours, dj waves 4 and 5 (applications counted as tick series)',win,n,ap)
print(w.points_line())
