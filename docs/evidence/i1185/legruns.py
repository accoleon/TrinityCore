"""Item 1185: leg runs over a bots-events window (read-only): legruns.py <window.sqlite> <t0 ms> [min_legs=20].
A run = consecutive Travel.steer.leg rows of one bot with the same caller and a dst within 1.0 yd of the run's
first dst. Prints every run of more than min_legs legs (guid, caller, legs, seconds, first t), the count per caller,
and for every Travel.navlink.approach 'walking' row the legs that followed in the next 2 s."""
import sqlite3, sys, json, collections
c = sqlite3.connect('file:' + sys.argv[1] + '?mode=ro', uri=True)
T0 = int(sys.argv[2]); MIN = int(sys.argv[3]) if len(sys.argv) > 3 else 20
runs = []; cur = {}
for t, g, p in c.execute("select t,guid,payload from event where subsystem='Travel' and feature='steer' and type='leg' and t>=? order by t", (T0,)):
    p = json.loads(p); k = (g, p['caller']); d = (p['dst_x'], p['dst_y'], p['dst_z'])
    r = cur.get(k)
    if r and abs(r['d'][0]-d[0]) <= 1 and abs(r['d'][1]-d[1]) <= 1 and abs(r['d'][2]-d[2]) <= 1:
        r['n'] += 1; r['end'] = t
    else:
        if r: runs.append(r)
        cur[k] = {'g': g, 'caller': p['caller'], 'd': d, 'n': 1, 'start': t, 'end': t}
runs += list(cur.values())
big = [r for r in runs if r['n'] > MIN]
print(f"runs {len(runs)}; runs of more than {MIN} legs: {len(big)}")
cnt = collections.Counter(r['caller'] for r in big)
print("per caller:", dict(cnt))
for r in big:
    print(f"  guid {r['g']} {r['caller']} legs {r['n']} {(r['end']-r['start'])/1000:.2f} s at +{(r['start']-T0)/1000:.1f} s dst {r['d']}")
print("navlink approach 'walking' rows: legs of that bot (caller dungeon_navlink_approach) within 2 s after")
for t, g in c.execute("select t,guid from event where subsystem='Travel' and feature='navlink' and type='approach' and json_extract(payload,'$.result')='walking' and t>=? order by t", (T0,)):
    n = c.execute("select count(*) from event where subsystem='Travel' and feature='steer' and type='leg' and guid=? and t between ? and ? and json_extract(payload,'$.caller')='dungeon_navlink_approach'", (g, t, t+2000)).fetchone()[0]
    print(f"  +{(t-T0)/1000:.1f} s guid {g} legs in 2 s {n}")
