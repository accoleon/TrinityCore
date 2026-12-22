"""Fetch the events the readers of this directory use through the Warcraft Logs response cache.
Usage: fetch.py OUT_DIR CODE FIGHT TANK_ID [PLAYER_ID ...]
Writes dd-CODE.json (the tank's damage) and, per player id, pl-CODE-ID.json (its damage and healing). ref-CODE.json holds meta, ab (abilities),
ac (actors), info (combatant info), tank and the tank's dt (damage taken), hl (healing), bf (buffs) and cs (casts)."""
import sys,json
sys.path.insert(0,'/home/accoleon/wowmidnight/tools/lib'); import wcl
w=wcl.GuardedWcl('/home/accoleon/wowmidnight-runtime/cache/warcraftlogs')
out,code,f,tank=sys.argv[1],sys.argv[2],int(sys.argv[3]),sys.argv[4]
r=w.query('{ reportData { report(code: "%s") { fights(fightIDs: [%d]) { startTime endTime keystoneLevel } masterData { actors { id name type subType gameID } abilities { gameID name type } } } } }'%(code,f))['reportData']['report']; fi=r['fights'][0]
def allev(typ,extra):
    ev=[];at=fi['startTime']
    while at:
        p=w.query('{ reportData { report(code: "%s") { events(dataType: %s, hostilityType: Friendlies, fightIDs: [%d], startTime: %d, endTime: %d, limit: 10000 %s) { data nextPageTimestamp } } } }'%(code,typ,f,at,fi['endTime'],extra))['reportData']['report']['events'];ev+=p['data'];at=p['nextPageTimestamp']
    return ev
info=w.query('{ reportData { report(code: "%s") { events(dataType: CombatantInfo, fightIDs: [%d], limit: 100) { data } } } }'%(code,f))['reportData']['report']['events']['data']
o=dict(code=code,fight=f,meta=fi,ab={a['gameID']:(a['name'],a['type']) for a in r['masterData']['abilities']},ac={a['id']:a for a in r['masterData']['actors']},info=info,tank=[int(tank)],
    dt=allev('DamageTaken',', includeResources: true, sourceID: '+tank),hl=allev('Healing',', targetID: '+tank),bf=allev('Buffs',', targetID: '+tank),cs=allev('Casts',', sourceID: '+tank))
json.dump(o,open(f'{out}/ref-{code}.json','w'))
json.dump(allev('DamageDone',', includeResources: true, sourceID: '+tank),open(f'{out}/dd-{code}.json','w'))
for i in sys.argv[5:]: json.dump(dict(dd=allev('DamageDone',', sourceID: '+i),hd=allev('Healing',', sourceID: '+i)),open(f'{out}/pl-{code}-{i}.json','w'))
print(w.points_line())
