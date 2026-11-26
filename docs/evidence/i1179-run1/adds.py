"""Item 1179: classify the Group.pull.add rows with link=none of a window: adds.py <window.sqlite> <add-spawns-world.tsv>.
The tsv is the world `creature` rows of the add spawns (MovementType, wander_distance, formation leader and its
MovementType). Per add: moving = the spawn or its formation leader walks waypoints (2) or wanders (1); home_to_spot =
2D distance from the spawn's home to the pull's hold spot; reach = the tank's spot inside the spawn's home aggro
radius (the add row's own tank distance is taken after it moved, so the home point is used)."""
import sqlite3, sys, json, collections, math
c = sqlite3.connect('file:' + sys.argv[1] + '?mode=ro', uri=True)
sp = {}
for i, line in enumerate(open(sys.argv[2])):
    if i == 0:
        continue
    f = line.rstrip('\n').split('\t')
    sp[int(f[0])] = dict(entry=int(f[1]), x=float(f[2]), y=float(f[3]), mt=int(f[5]), wander=float(f[6]), leader=int(f[7]), lmt=int(f[8]))
spots = {}
for g, n, x, y in c.execute("select json_extract(payload,'$.group'), json_extract(payload,'$.pull_n'), json_extract(payload,'$.spot_x'), json_extract(payload,'$.spot_y') from event where feature='pull' and type='hold_spot' and json_extract(payload,'$.result') in ('clear','none_clear')"):
    spots[(g, n)] = (x, y)
cls = collections.Counter()
rows = []
for g, pl in c.execute("select json_extract(payload,'$.group'), payload from event where feature='pull' and type='add' and json_extract(payload,'$.link')='none' order by t"):
    p = json.loads(pl)
    s = sp.get(p['spawn_id'])
    spot = spots.get((g, p['pull_n']))
    if not s:
        cls['no_spawn_row'] += 1
        continue
    moving = 'patrol' if (s['mt'] == 2 or s['lmt'] == 2) else ('wander' if s['mt'] == 1 else 'still')
    home = round(math.hypot(s['x'] - spot[0], s['y'] - spot[1]), 1) if spot else None
    kind = moving if moving != 'still' else ('still_home_within_25yd_of_spot' if home is not None and home <= 25 else 'still_far')
    cls[kind] += 1
    rows.append((g[-2:], p['pull_n'], p['name'], p['spawn_id'], moving, s['leader'], home, round(p['tank_yd'], 1), round(p['nearest_member_yd'], 1), p.get('victim')))
print("link=none adds by kind:", dict(cls))
for r in rows:
    print("  party %s pull %s %s spawn %s %s leader %s home_to_spot %s tank_yd %s nearest_member_yd %s victim %s" % r)
