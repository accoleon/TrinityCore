import json,sys,collections,statistics as st
sys.path.insert(0,'/home/accoleon/wowmidnight/tools/lib'); import wcl
S='/home/accoleon/wowmidnight-runtime/evidence/i1903eb/scratch'
w=wcl.GuardedWcl('/home/accoleon/wowmidnight-runtime/cache/warcraftlogs')
for o in json.load(open(S+'/ref.json')):
    code,f,s=o['code'],o['fight'],o['start']; ab=o['ab']; ci=o['ci']
    q=lambda t,x='':w.query('{ reportData { report(code: "%s") { events(dataType: %s, hostilityType: Friendlies, fightIDs: [%d], startTime: %d, endTime: %d, limit: 10000 %s) { data } } } }'%(code,t,f,s,s+240000,x))['reportData']['report']['events']['data']
    d=[x for x in q('Dispels') if x.get('extraAbilityGameID')==1234846]
    deb=[x for x in q('Debuffs',', abilityID: 1234846')]
    up={};life=[]
    for x in deb:
        t=x['targetID']
        if x['type']=='applydebuff': up[t]=x['timestamp']
        elif x['type']=='removedebuff' and t in up: life.append((x['timestamp'],t,(x['timestamp']-up.pop(t))/1e3))
    dt=lambda x:next((l[2] for l in life if l[1]==x['targetID'] and abs(l[0]-x['timestamp'])<60),None)
    print(code,f,'apps',sum(x['type']=='applydebuff' for x in deb),'stacks',sum(x['type']=='applydebuffstack' for x in deb),'dispels',len(d),'lifetimes med',round(st.median([l[2] for l in life] or [0]),1),'12s+:',sum(l[2]>=11.5 for l in life))
    c=collections.defaultdict(list)
    for x in d: c[(ab.get(str(x['abilityGameID'])),x['abilityGameID'],(ci.get(str(x['sourceID']))or{}).get('specID'))].append(dt(x))
    for k,v in c.items(): print('   ',k,v)
print(w.points_line())
