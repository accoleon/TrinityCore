import sys, json, collections
sys.path.insert(0,'/home/accoleon/wowmidnight/tools/lib')
import wcl as W
c=W.GuardedWcl('/home/accoleon/wowmidnight-runtime/cache/warcraftlogs', reserve=40)
REFS=[('YrXcwT3CxzbGtPQg',1,42.5),('4XywCMHbAdz9fcKr',15,72.8),('c8N64RMyFKbCwGJD',2,62.1),('vA1kCT6mPNJVq8yc',4,62.0),('T39wyHdYvPLpJMRG',43,63.3)]
B=5
out={}
for code,fid,cross in REFS:
    st=c.query('{ reportData { report(code: "%s") { fights(fightIDs: [%d]) { startTime endTime } masterData { actors { id name type subType petOwner } } } } }'%(code,fid))['reportData']['report']
    t0=st['fights'][0]['startTime']; t1=st['fights'][0]['endTime']
    actors={a['id']:a for a in st['masterData']['actors']}
    evs=[]; s=t0
    while s is not None:
        q='{ reportData { report(code: "%s") { events(dataType: DamageDone, hostilityType: Friendlies, fightIDs: [%d], startTime: %d, endTime: %d, filterExpression: "target.name in (\\"Echo of Jawae\\", \\"Restless Amani\\")", limit: 10000) { data nextPageTimestamp } } } }'%(code,fid,s,t1)
        e=c.query(q)['reportData']['report']['events']; evs+=e['data']; s=e['nextPageTimestamp']
    dq='{ reportData { report(code: "%s") { events(dataType: Deaths, hostilityType: Enemies, fightIDs: [%d], limit: 10000) { data } } } }'%(code,fid)
    deaths=c.query(dq)['reportData']['report']['events']['data']
    print(f"== {code}#{fid} crossing {cross}")
    for d in deaths:
        n=actors.get(d.get('targetID'),{}).get('name')
        if n in ('Echo of Jawae','Restless Amani'): print(f"   death {n}#{d.get('targetInstance')} t={(d['timestamp']-t0)/1000:.1f} (cross+{(d['timestamp']-t0)/1000-cross:.1f})")
    bk=collections.defaultdict(collections.Counter); src=collections.defaultdict(lambda:collections.defaultdict(set)); first={}
    for e in evs:
        if e.get('type')!='damage': continue
        n=actors.get(e.get('targetID'),{}).get('name'); inst=e.get('targetInstance',1)
        t=(e['timestamp']-t0)/1000; k=f"{'E' if n=='Echo of Jawae' else 'A'}{inst}"
        first.setdefault(k,t)
        b=int(t//B*B); a=e.get('amount',0)+e.get('absorbed',0)
        bk[b][k[0]+(k[1:] if k[0]=='E' else '')]+=a
        so=e.get('sourceID'); o=actors.get(so,{}); src[b][k[0]].add(o.get('petOwner') or so)
    print('   first hit:',{k:round(v-cross,1) for k,v in sorted(first.items(), key=lambda x:x[1]) if k[0]=='E' or True})
    for b in sorted(bk):
        d=bk[b]; print(f"   {b-cross:6.1f}", ' '.join(f"{k}:{v/B/1e6:4.2f}" for k,v in sorted(d.items())), ' src E%d A%d'%(len(src[b]['E']),len(src[b]['A'])))
    print('   live/cached',c.live,c.cached)
