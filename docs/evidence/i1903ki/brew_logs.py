"""Fetch ranked Brewmaster keystone runs from Warcraft Logs: talents, and the events of Shuffle, Healing Spheres, Expel Harm and the hero trees.
usage: brew_logs.py OUT.json RUNS [ENCOUNTER]"""
import json, sys
sys.path.insert(0, '/home/accoleon/wowmidnight/tools/lib'); sys.path.insert(0, '/home/accoleon/wowmidnight/tools')
import wcl
from pycommon import add_wowdb2
add_wowdb2()
from wowdb2 import open_table
DBC = '/home/accoleon/wowmidnight/data/dbc/enUS'
E, DEF = open_table('TraitNodeEntry', directory=DBC).by_id, open_table('TraitDefinition', directory=DBC).by_id
def spell_of(entry):
    e = E.get(entry); d = DEF.get(e.get('TraitDefinitionID')) if e else None
    return d.get('SpellID') if d else None
w = wcl.GuardedWcl('/home/accoleon/wowmidnight-runtime/cache/warcraftlogs', reserve=300)
enc = int(sys.argv[3]) if len(sys.argv) > 3 else 12825
rows = []
for page in (1, 2, 3):
    r = w.query('{ worldData { encounter(id: %d) { characterRankings(metric: dps, className: "Monk", specName: "Brewmaster", page: %d) } } }' % (enc, page))["worldData"]["encounter"]["characterRankings"].get("rankings") or []
    rows += r
print('ranked', len(rows))
n = int(sys.argv[2]); pick = rows[::max(1, len(rows) // n)][:n]
FIL = {'heal': ('Healing', '124507,178173,322101,1241109,216521'), 'buffs': ('Buffs', '215479,224863,1241109,451021,455071,1263631,386963,325190,1263641,116847,1262035,1262768,325153'),
       'casts': ('Casts', '121253,205523,100784,322729,322101,119582,115181,325153,1263438,1262159,116847,124506,124503,124507,178173,227291,1262765,100780,1241059,322507,115203,115399,132578,123986,322109'),
       'dmg': ('DamageDone', '450617,451250,388867,325153,1262159,1262765,386959,1263667,148187,115129,107270,121253,205523,123725,115181'), 'summ': ('Summons', '')}
out = []
for x in pick:
    code, fid = x['report']['code'], x['report']['fightID']
    try:
        q = '{ reportData { report(code: "%s") { fights(fightIDs: [%d]) { startTime endTime keystoneLevel } ci: events(fightIDs: [%d], dataType: CombatantInfo) { data } masterData { actors(type: "Player") { id name subType } } } } }' % (code, fid, fid)
        rep = w.query(q)["reportData"]["report"]
        ids = [a['id'] for a in rep['masterData']['actors'] if a['name'] == x['name']]
        ci = next((c for c in rep['ci']['data'] if c['sourceID'] in ids and c.get('specID') == 268), None)
        if not ci: continue
        me = ci['sourceID']; ev = {}
        for k, (dt, ab) in FIL.items():
            start, got = rep['fights'][0]['startTime'], []
            while start is not None:
                f = ', filterExpression: "ability.id in (%s)"' % ab if ab else ''
                p = w.query('{ reportData { report(code: "%s") { events(fightIDs: [%d], dataType: %s, sourceID: %d, startTime: %s, endTime: %s, limit: 10000, includeResources: true%s) { data nextPageTimestamp } } } }' % (code, fid, dt, me, start, rep['fights'][0]['endTime'], f))["reportData"]["report"]["events"]
                got += p['data']; start = p['nextPageTimestamp']
            ev[k] = got
        tal = {spell_of(t['id']): t.get('rank', 1) for t in ci.get('talentTree') or []}
        out.append(dict(code=code, fight=fid, name=x['name'], key=rep['fights'][0]['keystoneLevel'], dur=(rep['fights'][0]['endTime'] - rep['fights'][0]['startTime']) / 1000, ci={k: ci.get(k) for k in ('agility', 'stamina', 'versatilityDamageDone', 'critMelee', 'mastery', 'hasteMelee')}, talents={str(k): v for k, v in tal.items() if k}, ev=ev))
        print(code, fid, x['name'], rep['fights'][0]['keystoneLevel'], len(tal), {k: len(v) for k, v in ev.items()}, flush=True)
    except wcl.BudgetExhausted as e: print('budget', e); break
    except wcl.WclError as e: print(code, 'error', str(e)[:150])
json.dump(out, open(sys.argv[1], 'w'))
