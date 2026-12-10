"""Zone-in to first boss pull of one raid finder run, from the slice's bots-events.sqlite.

usage: walk.py <sqlite> <lfg_dungeon> <instance_id> <first-boss-name-substring>
Prints the landing, the pull time, the puller's trail every 10 s, the trash kills, and every out-of-combat interval of
10 s or more in which the puller moved less than 3 yd (a stall).
"""
import json, sqlite3, sys, math

db, lfg, inst, boss = sys.argv[1], int(sys.argv[2]), int(sys.argv[3]), sys.argv[4]
c = sqlite3.connect("file:%s?mode=ro" % db, uri=True)
land = None
for t, p in c.execute("select t, payload from event where map=3004 and subsystem='Group' and feature='run' and type='enter' order by t"):
    j = json.loads(p)
    if j.get("lfg_dungeon") == lfg and j.get("instance_id") == inst and j.get("what") == "landing":
        land = (t, j)  # the latest landing of this (lfg dungeon, instance id): instance ids restart at a worldserver restart
puller = None
for t, p in c.execute("select t, payload from event where map=3004 and subsystem='Group' and feature='run' and type='enter' and t between ? and ? order by t", (land[0] - 120000, land[0] + 60000)):
    j = json.loads(p)
    if j.get("lfg_dungeon") == lfg and j.get("instance_id") == inst and j.get("what") == "start":
        puller = j["puller"]
T0 = land[0]
g = c.execute("select guid from bot where name=?", (puller,)).fetchone()[0]
pull = c.execute("select min(t) from event where t>? and subsystem in ('Group','Combat') and payload like ?", (T0, '%' + boss + '%')).fetchone()[0]
print("landing (%.2f, %.2f, %.2f) lfg %d instance %d puller %s" % (land[1]["x"], land[1]["y"], land[1]["z"], lfg, inst, puller))
print("first boss pull at +%.1f s" % ((pull - T0) / 1000))
rows = c.execute("select t, x, y, z, subsystem, feature, type, payload from event where guid=? and map=3004 and t between ? and ? and x is not null order by t", (g, T0, pull)).fetchall()
print("\ntrail (10 s):")
nxt = 0
for t, x, y, z, *_ in rows:
    if t - T0 >= nxt:
        print("  +%5.0f s  (%.0f, %.0f, %.0f)" % ((t - T0) / 1000, x, y, z)); nxt = (t - T0) // 10000 * 10000 + 10000
print("\ntrash kills (puller's group):")
kills = c.execute("select t, payload from event where subsystem='Group' and feature='pull' and type='kill' and t between ? and ? order by t", (T0, pull)).fetchall()
for t, p in kills:
    j = json.loads(p)
    if j.get("instance_id") == inst:
        print("  +%5.0f s  %s (%s) spawn %s" % ((t - T0) / 1000, j["name"], j["entry"], j.get("spawn_id")))
# combat windows of the puller: from engage to fight_end
fights = []
start = None
for t, x, y, z, s, f, ty, p in rows:
    if s == 'Combat' and f in ('damage', 'rotation') and ty in ('engage', 'dealt', 'taken'):
        if start is None: start = t
        last = t
    if s == 'Combat' and ty == 'fight_end' and start is not None:
        fights.append((start, t)); start = None
if start is not None: fights.append((start, last))
def in_combat(t):
    return any(a - 1000 <= t <= b + 1000 for a, b in fights)
print("\nstalls (out of combat, moved < 3 yd for >= 10 s):")
ws = None; n = 0
pos = [(t, x, y) for t, x, y, *_ in rows]
i = 0
while i < len(pos):
    t0, x0, y0 = pos[i]
    j = i
    while j + 1 < len(pos) and math.hypot(pos[j + 1][1] - x0, pos[j + 1][2] - y0) < 3 and not in_combat(pos[j + 1][0]):
        j += 1
    end = pos[j][0]  # the last sample still within 3 yd: a gap with no samples before a sample far away is a walk
    if j + 1 < len(pos) and math.hypot(pos[j + 1][1] - x0, pos[j + 1][2] - y0) < 3:
        end = pos[j + 1][0]  # it stood there until the next fight began
    if not in_combat(t0) and end - t0 >= 10000 and math.hypot((pos[j + 1][1] if j + 1 < len(pos) else x0) - x0, 0) >= 0:
        why = [ty + ":" + json.loads(p).get("result", json.loads(p).get("hold", "")) for tt, *_r, s, f, ty, p in rows if t0 <= tt <= end and ty in ('regroup', 'healer_hold', 'hold_spot', 'conjure', 'sync')]
        print("  +%5.0f .. +%5.0f s (%.0f s) at (%.0f, %.0f): %s" % ((t0 - T0) / 1000, (end - T0) / 1000, (end - t0) / 1000, x0, y0, ", ".join(sorted(set(why)))[:200]))
        n += 1
    i = j + 1
print("  %d stall(s)" % n)
