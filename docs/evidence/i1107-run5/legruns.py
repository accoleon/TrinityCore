"""Item 1107: per-bot runs of consecutive Travel.steer.leg rows to one end (leg_x/leg_y/leg_z rounded to 1 yd), map 33.
usage: legruns.py <window.sqlite> [t0]"""
import sqlite3, sys, json, collections
c = sqlite3.connect('file:' + sys.argv[1] + '?mode=ro', uri=True)
t0 = int(sys.argv[2]) if len(sys.argv) > 2 else 0
runs = []; cur = {}
nleg = collections.Counter()
for g, t, pl in c.execute("select guid,t,payload from event where subsystem='Travel' and feature='steer' and type='leg' and map=33 and t>=? order by guid,t", (t0,)):
    p = json.loads(pl); k = (round(p['leg_x']), round(p['leg_y']), round(p['leg_z'])); cal = p.get('caller')
    nleg[cal] += 1
    r = cur.get(g)
    if r and r[0] == k:
        r[1] += 1; r[3] = t
    else:
        if r: runs.append((r[1], g, r[0], r[2], r[4]))
        cur[g] = [k, 1, t, t, cal]
        continue
for g, r in cur.items(): runs.append((r[1], g, r[0], r[2], r[4]))
over = [r for r in runs if r[0] > 20]
nm = dict(c.execute("select guid,name from bot"))
print("leg rows by caller:", dict(nleg))
print("runs > 20:", len(over), " max:", max((r[0] for r in runs), default=0))
for n, g, k, t, cal in sorted(runs, reverse=True)[:10]:
    print(f"  {n} legs {nm.get(g)} at {k} caller {cal}")
