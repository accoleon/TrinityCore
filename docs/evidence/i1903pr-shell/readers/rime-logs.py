#!/usr/bin/env python3
"""rime-logs.py LOG.pkl...: every Rimeshatter circle of the logged Sentinel fights: how far outside the storm's eye, who stood in it, what he cast, what it cost.
Positions are Warcraft Logs' x, y over 100; the core's last place stands for the circle's centre (within 10 yd of it)."""
import bisect, collections, math, pickle, sys
CIRCLE, HIT, DETONATION, TEMPEST, OUTSIDE = 1263585, 1263590, 1263597, 1235656, 1297749
IMMUNE = {642: 'Divine Shield', 45438: 'Ice Block', 186265: 'Turtle', 31224: 'Cloak', 48707: 'AMS', 1022: 'BoP', 204018: 'Spellwarding', 498: 'Divine Protection'}
for f in sys.argv[1:]:
    o = pickle.load(open(f, 'rb')); act, pl = o['act'], o['pl']
    name = lambda i: pl[i]['spec'] + '/' + pl[i]['role'] if i in pl else act.get(i, {}).get('name', str(i))
    pos = collections.defaultdict(list); ev = []; seen = set()
    for key, L in o['ev'].items():
        for e in L:
            i = (e['s'], e['type'], e.get('sourceID'), e.get('sourceInstance'), e.get('targetID'), e.get('targetInstance'), e.get('abilityGameID'), e.get('amount'), key[0])
            if i in seen: continue
            seen.add(i); e['k'] = key; ev.append(e)
            if 'x' in e and 'resourceActor' in e:
                a = (e.get('sourceID'), e.get('sourceInstance', 0)) if e['resourceActor'] == 1 else (e.get('targetID'), e.get('targetInstance', 0))
                pos[a].append((e['s'], e['x'] / 100, e['y'] / 100))
    for v in pos.values(): v.sort()
    ev.sort(key=lambda e: e['s'])
    def at(a, t, tol=2.0):
        v = pos.get(a) or []
        i = bisect.bisect_left(v, (t,)); c = [x for x in v[max(0, i - 1):i + 1] if abs(x[0] - t) <= tol]
        return min(c, key=lambda x: abs(x[0] - t))[1:] if c else None
    d = lambda a, b: math.hypot(a[0] - b[0], a[1] - b[1]) if a and b else -1
    boss = next((a for a in pos if act.get(a[0], {}).get('name') == 'Sentinel of Winter'), None)
    storms = sorted({round(e['s'], 1) for e in ev if e.get('abilityGameID') == TEMPEST and e['type'] == 'cast'})
    marks = sorted({round(e['s'], 1) for e in ev if e.get('abilityGameID') in (HIT, DETONATION) and e['type'] == 'damage'})
    print('==', f.split('/')[-1], 'tempest', storms, 'circle ends', marks)
    print('  outside-the-eye ticks:', [(round(e['s'], 1), name(e['targetID']), e.get('amount', 0) // 1000) for e in ev if e.get('abilityGameID') == OUTSIDE and e['type'] == 'damage'][:40])
    circles = [(e['s'], e.get('abilityGameID'), (e['sourceID'], e.get('sourceInstance', 0))) for e in ev if e.get('abilityGameID') == CIRCLE and e['type'] == 'cast']
    print('  circle casts', [(round(t, 1), name(s[0])) for t, a, s in circles])
    for t in marks:
        hits = [e for e in ev if e.get('abilityGameID') in (HIT, DETONATION) and e['type'] == 'damage' and abs(e['s'] - t) < 0.06]
        storm = [s for s in storms if s - 4 <= t <= s + 9]
        for e in hits:
            p = at((e['targetID'], 0), t); b = at(boss, t, 6)
            casts = [(round(c['s'] - t, 1), c.get('abilityGameID')) for c in ev if c['type'] == 'cast' and c.get('sourceID') == e['targetID'] and t - 7 <= c['s'] <= t + 1.5 and c['k'][0] == 'Casts']
            print(f"  {t:7.1f} {'HIT' if e['abilityGameID'] == HIT else 'DETONATION'} {name(e['targetID'])} {e.get('amount', 0) // 1000}k absorbed {e.get('absorbed', 0) // 1000}k, {d(p, b):.1f} yd from the boss, storm {[round(t - s, 1) for s in storm]}, immune {[IMMUNE[c[1]] for c in casts if c[1] in IMMUNE]}, casts {sorted(set(casts))}")
