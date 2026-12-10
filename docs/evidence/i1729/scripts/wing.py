"""One raid finder wing run of The Venomous Abyss from the slice's bots-events.sqlite (read-only).

usage: wing.py <sqlite> <lfg_dungeon> <instance_id> [--since-ms T]
Prints the landing, the guide the run loaded, every guide step row, every pull (time from landing, picker, target and
its position, the puller's position), the kills of bosses, the puller's trail every 10 s, and every out-of-combat
interval of 10 s or more in which the puller moved less than 3 yd (a stall).
"""
import json, math, sqlite3, sys

db, lfg, inst = sys.argv[1], int(sys.argv[2]), int(sys.argv[3])
since = int(sys.argv[5]) if len(sys.argv) > 5 and sys.argv[4] == "--since-ms" else 0
c = sqlite3.connect("file:%s?mode=ro" % db, uri=True)
land = puller = guide = None
for t, p in c.execute("select t, payload from event where map=3004 and subsystem='Group' and feature='run' and type='enter' "
                      "and t>=? order by t", (since,)):
    j = json.loads(p)
    if j.get("lfg_dungeon") != lfg or j.get("instance_id") != inst:
        continue
    if j.get("what") == "landing" and land is None:
        land = (t, j)
    elif j.get("what") == "start" and puller is None:
        puller = j["puller"]
    elif j.get("what") == "guide" and guide is None:
        guide = (t, j)
T0 = land[0]
rel = lambda t: (t - T0) / 1000.0
print("landing (%.1f, %.1f, %.1f) lfg %d instance %d puller %s" % (land[1]["x"], land[1]["y"], land[1]["z"], lfg, inst, puller))
if guide:
    g = guide[1]
    print("guide +%.1f s: %s source %s raid_finder_wing %s steps %s" % (rel(guide[0]), g.get("guide"), g.get("source"),
                                                                       g.get("raid_finder_wing"), g.get("steps")))
pg = c.execute("select guid from bot where name=?", (puller,)).fetchone()[0]
end = c.execute("select max(t) from event where map=3004").fetchone()[0]

def pos_at(t):
    r = c.execute("select x, y, z from event where guid=? and map=3004 and x is not null and t<=? order by t desc limit 1",
                  (pg, t)).fetchone()
    return r or (float("nan"),) * 3

print("\nguide steps:")
for t, ty, p in c.execute("select t, type, payload from event where map=3004 and subsystem='Guide' and feature='step' "
                          "and type in ('open','done','failed','advanced','gave_up','skipped','walk_gave_up') and t>=? order by t", (T0,)):
    j = json.loads(p)
    if j.get("instance_id") != inst:
        continue
    print("  +%6.1f s  %-8s %s %s %s" % (rel(t), ty, j.get("step"), j.get("action"), j.get("npc_name") or j.get("objective") or "",
                                       ), {k: j[k] for k in ("reason", "result", "distance", "step_x", "step_y") if k in j})
print("\npulls (puller position at the pull):")
for t, p in c.execute("select t, payload from event where subsystem='Group' and feature='pull' and type='pull' and t>=? order by t", (T0,)):
    j = json.loads(p)
    if j.get("instance_id") != inst or j.get("result") != "pulling":
        continue
    x, y, z = pos_at(t)
    print("  +%6.1f s  #%s %-10s %s (%s) pack %s at (%.0f, %.0f)  puller (%.0f, %.0f, %.0f)" % (
        rel(t), j.get("pull_n"), j.get("picker"), j.get("name"), j.get("entry"), j.get("pack"), j.get("target_x", 0),
        j.get("target_y", 0), x, y, z))
print("\nkills (bosses, and the trash count):")
trash = 0
for t, p in c.execute("select t, payload from event where subsystem='Group' and feature='pull' and type='kill' and t>=? order by t", (T0,)):
    j = json.loads(p)
    if j.get("instance_id") != inst:
        continue
    if j.get("entry") in (259927, 257361, 257368):
        print("  +%6.1f s  %s (%s)" % (rel(t), j["name"], j["entry"]))
    else:
        trash += 1
print("  trash kills: %d" % trash)
print("\nwipes / run end:")
for t, ty, p in c.execute("select t, type, payload from event where subsystem='Group' and feature='run' and type in ('wipe','end','recover') and t>=? order by t", (T0,)):
    j = json.loads(p)
    if j.get("instance_id") == inst or j.get("group"):
        print("  +%6.1f s  %s %s" % (rel(t), ty, {k: j[k] for k in list(j)[:8]}))
rows = c.execute("select t, x, y, z, subsystem, feature, type from event where guid=? and map=3004 and t>=? and x is not null "
                 "order by t", (pg, T0)).fetchall()
print("\ntrail (10 s):")
nxt = 0
for t, x, y, z, *_ in rows:
    if t - T0 >= nxt:
        print("  +%5.0f s  (%.0f, %.0f, %.0f)" % (rel(t), x, y, z))
        nxt = (t - T0) // 10000 * 10000 + 10000
# stalls: out-of-combat windows (no Combat event by the puller for 10 s) where the puller moved < 3 yd over >= 10 s
print("\nstalls (puller out of combat, moved < 3 yd for >= 10 s):")
combat = [t for (t,) in c.execute("select t from event where guid=? and subsystem='Combat' and t>=?", (pg, T0))]
import bisect
def in_combat(t):
    i = bisect.bisect_right(combat, t)
    return i > 0 and t - combat[i - 1] < 6000
n = 0
i = 0
while i < len(rows):
    t0, x0, y0 = rows[i][0], rows[i][1], rows[i][2]
    j = i
    while j + 1 < len(rows) and math.hypot(rows[j + 1][1] - x0, rows[j + 1][2] - y0) < 3:
        j += 1
    if rows[j][0] - t0 >= 10000 and not any(in_combat(r[0]) for r in rows[i:j + 1]):
        n += 1
        print("  +%6.1f s .. +%6.1f s at (%.0f, %.0f, %.0f)" % (rel(t0), rel(rows[j][0]), x0, y0, rows[i][3]))
    i = j + 1
print("  %d stall(s)" % n)
print("\nlast event +%.1f s" % rel(end))
