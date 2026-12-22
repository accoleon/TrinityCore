"""Fetch the events of ranked Brewmasters that hold the rarer talents.  usage: talent_logs.py talents.json OUT.json SPELL:COUNT ..."""
import json, sys
sys.path.insert(0, '/home/accoleon/wowmidnight/tools/lib'); sys.path.insert(0, '/home/accoleon/wowmidnight/tools')
import wcl
w = wcl.GuardedWcl('/home/accoleon/wowmidnight-runtime/cache/warcraftlogs', reserve=120)
P = [tuple(x[:3]) + (tuple(x[3]),) for v in json.load(open(sys.argv[1])).values() for x in v]; pick = {}
for a in sys.argv[3:]:
    s, n = map(int, a.split(':')); have = [p for p in P if s in p[3]]; got = sum(1 for p in have if p[:2] in pick)
    for p in have[::max(1, len(have) // n)]:
        if got >= n: break
        if p[:2] not in pick: pick[p[:2]] = p; got += 1
B = '215479,451021,455071,1263631,386963,325190,1263641,116847,1262035,1262768,325153,1241109,132578,228563,1262608,454498'
C_ = '121253,205523,322729,322101,119582,115181,325153,1263438,1262765,116847,124506,124503,227291,100780,1241059,322507,115203,115399,132578,454523'
DM = '450617,451250,388867,325153,1262159,1262765,386959,1263667,148187,121253,205523,115181,107270,1,227291'
out = []
for (code, fid), p in pick.items():
    try:
        rep = w.query('{ reportData { report(code: "%s") { fights(fightIDs: [%d]) { startTime endTime keystoneLevel difficulty } ci: events(fightIDs: [%d], dataType: CombatantInfo) { data } } } }' % (code, fid, fid))["reportData"]["report"]
        cis = [c for c in rep['ci']['data'] if c.get('specID') == 268]
        f = rep['fights'][0]
        for ci in cis[:1]:
            me = ci['sourceID']; ev = {}
            for k, dt, who, ab in (('buffs', 'Buffs', 'sourceID', B), ('casts', 'Casts', 'sourceID', C_), ('dmg', 'DamageDone', 'sourceID', DM), ('heal', 'Healing', 'sourceID', '124507,178173,322101,1241109,1263631'), ('taken', 'DamageTaken', 'targetID', '')):
                start, got = f['startTime'], []; end = min(f['endTime'], f['startTime'] + 600000)
                while start is not None and start < end:
                    q = w.query('{ reportData { report(code: "%s") { events(fightIDs: [%d], dataType: %s, %s: %d, startTime: %s, endTime: %s, limit: 10000, includeResources: true%s) { data nextPageTimestamp } } } }' % (code, fid, dt, who, me, start, end, ', filterExpression: "ability.id in (%s)"' % ab if ab else ''))["reportData"]["report"]["events"]
                    got += q['data']; start = q['nextPageTimestamp']
                ev[k] = got
            out.append(dict(code=code, fight=fid, enc=p[2], key=f['keystoneLevel'], talents=p[3], n=len(cis), ci={k: ci.get(k) for k in ('agility', 'versatilityDamageDone', 'critMelee', 'mastery', 'hasteMelee')}, gear=[g.get('id') for g in ci['gear']], start=f['startTime'], ev=ev))
            print(code, fid, p[2], {k: len(v) for k, v in ev.items()}, flush=True)
    except wcl.BudgetExhausted as e: print('budget', e); break
    except wcl.WclError as e: print(code, str(e)[:150])
json.dump(out, open(sys.argv[2], 'w')); print(w.points_line())
