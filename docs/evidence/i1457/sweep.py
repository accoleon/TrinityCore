#!/usr/bin/env python3
"""Waking Shores guide sweep: talk/accept/turnin rows from a step_order on whose npc has no spawn
within RADIUS yd of the row's point (map 2444) in the slice world DB, with LoreWalker's spawns there.

Usage: sweep.py <slice> [from_step]   (run from the repo root)
"""
import math, subprocess, sys

SLICE = sys.argv[1]
FROM = int(sys.argv[2]) if len(sys.argv) > 2 else 444
GUIDE = r"Leveling Guides\\Dragonflight (10-70)\\Full Zones (Story + Side Quests)\\Intro & The Waking Shores (Full Zone)"
MAP, RADIUS = 2444, 60.0


def slice_db(sql, database="characters"):
    out = subprocess.run(["tools/observe/observe", SLICE, "db", "--database", database, sql],
                         check=True, capture_output=True, text=True).stdout.splitlines()
    return [l.split("\t") for l in out[1:] if l]


def lw_db(sql):
    cmd = 'mysql -N -uroot -p"$MYSQL_ROOT_PASSWORD" world -e "%s" 2>/dev/null' % sql.replace('"', '\\"')
    out = subprocess.run(["docker", "exec", "lw1215-mysql", "sh", "-c", cmd],
                         check=True, capture_output=True, text=True).stdout.splitlines()
    return [l.split("\t") for l in out if l]


steps = slice_db(
    "SELECT step_order, action, IFNULL(quest_id,0), IFNULL(npc_id,0), IFNULL(npc_name,''), world_x, world_y "
    f"FROM bot_guide_step WHERE guide='{GUIDE}' AND step_order >= {FROM} "
    "AND action IN ('talk','accept','turnin') AND map_id = 2444 AND world_x IS NOT NULL ORDER BY step_order, id")

quests = sorted({int(s[2]) for s in steps if int(s[2])})
qlist = ",".join(map(str, quests)) or "0"
starters, enders = {}, {}
for q, n in slice_db(f"SELECT quest, id FROM creature_queststarter WHERE quest IN ({qlist})", "world"):
    starters.setdefault(int(q), set()).add(int(n))
for q, n in slice_db(f"SELECT quest, id FROM creature_questender WHERE quest IN ({qlist})", "world"):
    enders.setdefault(int(q), set()).add(int(n))

rows = []  # (step, action, quest, npc set, label, x, y)
for so, act, q, npc, name, x, y in steps:
    q, npc = int(q), int(npc)
    if npc:
        npcs = {npc}
    elif act == "accept":
        npcs = starters.get(q, set())
    elif act == "turnin":
        npcs = enders.get(q, set())
    else:
        npcs = set()
    rows.append((int(so), act, q, npcs, name, float(x), float(y)))

entries = sorted({n for r in rows for n in r[3]})
elist = ",".join(map(str, entries)) or "0"
here, lw = {}, {}
for g, e, x, y, z, ph in slice_db(
        f"SELECT guid,id,position_x,position_y,position_z,PhaseId FROM creature WHERE map={MAP} AND id IN ({elist})", "world"):
    here.setdefault(int(e), []).append((g, float(x), float(y), float(z), ph))
for g, e, x, y, z, ph in lw_db(
        f"SELECT guid,id,position_x,position_y,position_z,PhaseId FROM creature WHERE map={MAP} AND id IN ({elist})"):
    lw.setdefault(int(e), []).append((g, float(x), float(y), float(z), ph))


def near(spawns, x, y):
    return [s for s in spawns if math.hypot(s[1] - x, s[2] - y) <= RADIUS]


print("step\taction\tquest\tnpc\tname\tx\ty\tresult")
for so, act, q, npcs, name, x, y in rows:
    if not npcs:
        print(f"{so}\t{act}\t{q}\t-\t{name}\t{x:.1f}\t{y:.1f}\tno npc resolved")
        continue
    if any(near(here.get(n, []), x, y) for n in npcs):
        continue
    cands = [(n, s) for n in npcs for s in near(lw.get(n, []), x, y)]
    if cands:
        desc = "; ".join(f"LW {n} guid {s[0]} ({s[1]:.1f},{s[2]:.1f},{s[3]:.1f}) phase {s[4]}" for n, s in cands)
    else:
        desc = "MISSING here and in LW within %d yd" % RADIUS
    print(f"{so}\t{act}\t{q}\t{','.join(map(str, sorted(npcs)))}\t{name}\t{x:.1f}\t{y:.1f}\t{desc}")
