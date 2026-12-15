# Retail positions in a span: wclpos.py CODE FIGHT T0 T1 -> per actor (name/spec) the mean x,y of the events that carry its
# position (damage done and taken with includeResources), plus the twins and Spawn of Vexhul.
import sys, collections
sys.path.insert(0, '/home/accoleon/wowmidnight/tools/lib')
import wcl as wcllib
w = wcllib.GuardedWcl('/home/accoleon/wowmidnight-runtime/cache/warcraftlogs', reserve=40)
code, fid, a, b = sys.argv[1], int(sys.argv[2]), float(sys.argv[3]), float(sys.argv[4])
rep = w.query('{ reportData { report(code: "%s") { fights { id startTime } masterData { actors { id name type subType petOwner gameID } } } } }' % code)['reportData']['report']
s = [f for f in rep['fights'] if f['id'] == fid][0]['startTime']
actors = {x['id']: x for x in rep['masterData']['actors']}
pos = collections.defaultdict(list)
for dt in ('DamageDone', 'DamageTaken'):
    st = s + int(a * 1000)
    while st:
        d = w.query('{ reportData { report(code: "%s") { events(dataType: %s, fightIDs: [%d], startTime: %d, endTime: %d, includeResources: true, limit: 10000) { data nextPageTimestamp } } } }' % (code, dt, fid, st, s + int(b * 1000)))['reportData']['report']['events']
        for e in d['data']:
            if 'x' not in e: continue
            rid = e.get('resourceActor') == 2 and e.get('targetID') or e.get('sourceID')
            if rid is None: continue
            pos[(rid, e.get('targetInstance') if e.get('resourceActor') == 2 else e.get('sourceInstance'))].append((e['timestamp'] - s, e['x'] / 100.0, e['y'] / 100.0))
        st = d.get('nextPageTimestamp')
for (rid, inst), p in sorted(pos.items(), key=lambda kv: str(actors.get(kv[0][0], {}).get('name'))):
    ac = actors.get(rid, {})
    if ac.get('type') == 'Pet': continue
    name = ac.get('name') if ac.get('type') == 'NPC' else '%s-%s#%d' % (ac.get('type'), ac.get('subType'), rid)
    p.sort()
    print('%-28s %-3s n=%3d  first %.1f s (%.1f, %.1f)  last %.1f s (%.1f, %.1f)' % (name, inst or '', len(p), p[0][0] / 1000, p[0][1], p[0][2], p[-1][0] / 1000, p[-1][1], p[-1][2]))
