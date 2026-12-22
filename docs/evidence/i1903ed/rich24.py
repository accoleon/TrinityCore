"""The raid haste casts over the whole keystone run of the ten ranked +24 Den of Nalorakk kills (wcl-ref's kills)."""
import sys,json,os; sys.path.insert(0,'/home/accoleon/wowmidnight/tools/lib'); import wcl
K=[('JGXt7TkQ2gm3FWfR',24),('Rq8vjW6TXLaMwYPA',1),('GmjDn46rYhbKHzfw',46),('KhbZy8Rv6kdWtn2J',17),('yPzJCYb8vj47m6XT',14),('8BqC96DTHvNWznad',1),('mQPWyT92Jgxja7f8',44),('CX2H3BzaRfc6gykG',6),('XFpByWGchV6NZCjJ',18),('Hdtf12BZwkzy8WAc',2)]
from pathlib import Path
w=wcl.Wcl(Path('/home/accoleon/wowmidnight-runtime/cache/warcraftlogs'))
B={241812:'Hoardmonger',244100:'Sentinel',246404:'Nalorakk'}
for code,f in K:
    q='{ reportData { report(code: "%s") { fights(fightIDs: [%d]) { id keystoneLevel startTime endTime dungeonPulls { id name startTime endTime encounterID enemyNPCs { gameID minimumInstanceID maximumInstanceID } } } } } }'%(code,f)
    d=w.query(q); d=d.get('data',d); F=d['reportData']['report']['fights'][0]; s=F['startTime']
    q='{ reportData { report(code: "%s") { events(fightIDs: [%d], dataType: Casts, hostilityType: Friendlies, startTime: %d, endTime: %d, limit: 1000, filterExpression: "ability.id IN (2825,32182,80353,390386,264667,272678,466904) AND type = \'cast\'") { data nextPageTimestamp } } } }'%(code,f,s,F['endTime'])
    d=w.query(q); d=d.get('data',d); ev=d['reportData']['report']['events']['data']
    ts=[]
    for e in ev:
        t=(e['timestamp']-s)/1000
        if not ts or t-ts[-1][0]>5: ts.append((t,e['abilityGameID']))
    out=[]
    for t,a in ts:
        p=[p for p in F['dungeonPulls'] if p['startTime']-3000<=e_ts(s,t)<=p['endTime']] if False else [p for p in F['dungeonPulls'] if p['startTime']-3000<=s+t*1000<=p['endTime']]
        p=p[0] if p else None
        n=sum((x['maximumInstanceID'] or 1)-(x['minimumInstanceID'] or 1)+1 for x in (p['enemyNPCs'] or [])) if p else 0
        out.append(f"{t:.0f}s {'BOSS ' if p and p['encounterID'] else ''}{p['name'] if p else '-'} (+{(s+t*1000-p['startTime'])/1000 if p else 0:.0f}s of {(p['endTime']-p['startTime'])/1000 if p else 0:.0f}s, {n} enemies)")
    bosses=[f"{p['name']} {(p['startTime']-s)/1000:.0f}-{(p['endTime']-s)/1000:.0f}" for p in F['dungeonPulls'] if p['encounterID']]
    print(f"{code}#{f} +{F['keystoneLevel']} {(F['endTime']-s)/1000:.0f}s | {'; '.join(bosses)}\n    "+' | '.join(out))
