import sys, os
from pathlib import Path
sys.path.insert(0,'/home/accoleon/wowmidnight/tools/lib')
import wcl
w=wcl.Wcl(Path(os.environ.get('RUNTIME_ROOT','/home/accoleon/wowmidnight-runtime'))/'cache'/'warcraftlogs')
code,fight,fs,a,b=sys.argv[1],int(sys.argv[2]),int(sys.argv[3]),float(sys.argv[4]),float(sys.argv[5])
def ev(dt,host,expr):
    out,start=[],fs+int(a*1000)
    while True:
        q=('{ reportData { report(code: "%s") { events(dataType: %s, hostilityType: %s, fightIDs: [%d], startTime: %d, endTime: %d, filterExpression: "%s", includeResources: true, limit: 10000) { data nextPageTimestamp } } } }'%(code,dt,host,fight,start,fs+int(b*1000),expr))
        e=w.query(q)['reportData']['report']['events']; out+=e['data']; start=e.get('nextPageTimestamp')
        if not start: return out
dmg=ev('DamageTaken','Enemies','target.name = \\"The Hoardmonger\\"')
casts=ev('Casts','Enemies','source.name = \\"The Hoardmonger\\"')
t0=None; rows=[]
for e in dmg:
    if e.get('hitPoints') is None: continue
    if t0 is None: t0=e['timestamp']
    rows.append(((e['timestamp']-t0)/1000, 100*e['hitPoints']/e['maxHitPoints'], e['x']/100, e['y']/100, 'hp'))
for e in casts:
    if t0 and e['type'] in ('begincast','cast'): rows.append(((e['timestamp']-t0)/1000, None, (e.get('x') or 0)/100, (e.get('y') or 0)/100, '%s %d'%(e['type'],e['abilityGameID'])))
rows.sort(key=lambda r:(r[0],r[4]))
last=-9
for r in rows:
    if r[4]=='hp' and r[0]-last<1.0: continue
    if r[4]=='hp': last=r[0]
    print('%6.1f %6s %8.1f %8.1f %s'%(r[0], '%.1f'%r[1] if r[1] is not None else '', r[2], r[3], r[4]))
