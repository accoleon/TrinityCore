"""Chi Wave: the hits and heals of each wave in logged fights.  usage: chi_wave_ref.py wcl-talents.json"""
import sys, json, collections as C, statistics as st
sys.path.insert(0, '/home/accoleon/wowmidnight/tools/lib'); sys.path.insert(0, '/home/accoleon/wowmidnight/tools')
import wcl
w = wcl.GuardedWcl('/home/accoleon/wowmidnight-runtime/cache/warcraftlogs', reserve=100)
for r in json.load(open(sys.argv[1])):
    if 450391 not in r['talents']: continue
    me = r['ev']['casts'][0]['sourceID']; ev = []; f = w.query('{ reportData { report(code: "%s") { fights(fightIDs: [%d]) { startTime endTime } } } }' % (r['code'], r['fight']))["reportData"]["report"]["fights"][0]
    for k in ('DamageDone', 'Healing'):
        ev += w.query('{ reportData { report(code: "%s") { events(fightIDs: [%d], dataType: %s, sourceID: %d, startTime: %s, endTime: %s, limit: 5000, filterExpression: "ability.id in (132467,132463)") { data } } } }' % (r['code'], r['fight'], k, me, f['startTime'], f['endTime']))["reportData"]["report"]["events"]["data"]
    ev.sort(key=lambda x: x['timestamp']); W = []
    for x in ev:
        if W and x['timestamp'] - W[-1][-1]['timestamp'] < 3000: W[-1].append(x)
        else: W.append([x])
    ks = [x['timestamp'] for x in r['ev']['casts'] if x['abilityGameID'] == 121253]
    print(r['code'], 'waves', len(W), 'events a wave', C.Counter(map(len, W)).most_common(6), 'order', C.Counter(''.join('D' if x['abilityGameID'] == 132467 else 'h' for x in g) for g in W).most_common(3), 'ms between', st.median(b['timestamp'] - a['timestamp'] for g in W for a, b in zip(g, g[1:])) if any(len(g) > 1 for g in W) else None, 'after Keg Smash', st.median(min((g[0]['timestamp'] - k for k in ks if k <= g[0]['timestamp']), default=0) for g in W) if W else None, 's between waves', st.median((b[0]['timestamp'] - a[0]['timestamp']) / 1000 for a, b in zip(W, W[1:])) if len(W) > 1 else None)
print(w.points_line())
