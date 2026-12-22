"""Each Oxen Fortitude 1242197 of three cached +24 Brewmasters against the Gai Plin heal of the same Purifying Brew.
Usage: oxen.py SCRATCH_DIR"""
import sys,json,collections,statistics as st
S=sys.argv[1]
sys.path.insert(0,'/home/accoleon/wowmidnight/tools/lib'); import wcl
w=wcl.GuardedWcl('/home/accoleon/wowmidnight-runtime/cache/warcraftlogs')
for code,f in(('Rq8vjW6TXLaMwYPA',1),('vR8tTGzc4XkYZJBN',5),('GTX9FJpVA7yBbQYc',4)):
    o=json.load(open(f'{S}/ref-{code}.json')); fi=o['meta']; T=o['tank'][0]
    ev=w.query('{ reportData { report(code: "%s") { events(dataType: Healing, hostilityType: Friendlies, fightIDs: [%d], startTime: %d, endTime: %d, limit: 10000, abilityID: 1242197, includeResources: true) { data nextPageTimestamp } } } }'%(code,f,fi['startTime'],fi['endTime']))['reportData']['report']['events']['data']
    gp=[(h['timestamp'],h.get('amount',0)+h.get('overheal',0)) for h in o['hl'] if h['abilityGameID']==383701 and h['type']=='heal']
    pc=[c['timestamp'] for c in o['cs'] if c['abilityGameID']==119582 and c['type']=='cast']
    ni=[c['timestamp'] for c in o['cs'] if c['abilityGameID']==132578 and c['type']=='cast']
    print(code,len(ev),'purifies',len(pc),'niuzao',ni,'maxhp',o['info'][0].get('stamina'))
    for e in ev:
        x=e.get('amount',0)+e.get('overheal',0); g=min(gp,key=lambda q:abs(q[0]-e['timestamp']))
        print('  ',e['timestamp'],'src',e['sourceID'],'tgt',e['targetID'],'amt',e.get('amount'),'over',e.get('overheal'),'hit',e['hitType'],'hp',e.get('hitPoints'),e.get('maxHitPoints'),'AP',e.get('attackPower'),'GP',g[0]-e['timestamp'],g[1],'ratio to GP %.4f'%(x/g[1]),'purify dt',min((e['timestamp']-p for p in pc),key=abs))
print(w.points_line())
