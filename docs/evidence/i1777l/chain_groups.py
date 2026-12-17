#!/usr/bin/env python3
"""Den of Nalorakk: the reference's trash pulls as spawn groups (one-to-one nearest pairing, den_ref.py's rule).

Each world `creature` spawn of map 2825 whose entry the reference fought in a trash pull is paired with the nearest
still-free reference enemy of the same entry (shortest distances first; reference position = first damage target
position, Warcraft Logs x = -game Y x 100, y = game X x 100). A reference enemy belongs to the pull where it died, else
its first hit's. A pair farther than MAX_YD is left out (the reference enemy came from somewhere else).

Usage: chain_groups.py <ref.json> <spawns.tsv> [--sql]"""
import json, math, sys
MAX_YD = float(sys.argv[sys.argv.index("--max-yd") + 1]) if "--max-yd" in sys.argv else 40.0
BOSSES = {241812, 244100, 246404}
ref = json.load(open(sys.argv[1]))
spawns = []
for line in open(sys.argv[2]):
    a = line.rstrip("\n").split("\t")
    if a[0].isdigit():
        spawns.append((int(a[0]), int(a[1]), float(a[2]), float(a[3])))
home = {}
for p in ref["pulls"]:
    for e in p["enemies"]:
        if e["death_s"] is not None:
            home[(e["actor"], e["instance"])] = p["id"]
for p in ref["pulls"]:
    for e in p["enemies"]:
        home.setdefault((e["actor"], e["instance"]), p["id"])
pts = []
for p in ref["pulls"]:
    if p["boss"]:
        continue
    for e in p["enemies"]:
        if home[(e["actor"], e["instance"])] == p["id"] and e["entry"] not in BOSSES and e["x"] is not None:
            pts.append((e["entry"], e["y"] / 100.0, -e["x"] / 100.0, p["id"], p["name"], e["name"]))
ents = {q[0] for q in pts}
cand = []
for i, (g, ent, x, y) in enumerate(spawns):
    if ent not in ents:
        continue
    for j, q in enumerate(pts):
        if q[0] == ent:
            cand.append((math.hypot(q[1] - x, q[2] - y), i, j))
used_s, used_r, pairs = set(), set(), []
for d, i, j in sorted(cand):
    if i in used_s or j in used_r or d > MAX_YD:
        continue
    used_s.add(i); used_r.add(j)
    pairs.append((pts[j][3], spawns[i], pts[j], d))
groups = {}
for pid, s, q, d in pairs:
    groups.setdefault(pid, []).append((s, q, d))
names = {p["id"]: p["name"] for p in ref["pulls"]}
sizes = {p["id"]: sum(1 for e in p["enemies"] if home[(e["actor"], e["instance"])] == p["id"] and e["entry"] not in BOSSES) for p in ref["pulls"]}
if "--sql" in sys.argv:
    for pid in sorted(groups):
        for s, q, d in groups[pid]:
            print(f"(2825, {pid}, {s[0]}, {s[1]}),  -- {q[5]}, {d:.1f} yd from the reference enemy")
    sys.exit(0)
for pid in sorted(groups):
    g = groups[pid]
    xs = [s[2] for s, _, _ in g]; ys = [s[3] for s, _, _ in g]
    cx, cy = sum(xs) / len(xs), sum(ys) / len(ys)
    span = max(math.hypot(a[2] - b[2], a[3] - b[3]) for a, _, _ in g for b, _, _ in g)
    by = {}
    for s, q, d in g:
        by[q[5]] = by.get(q[5], 0) + 1
    print(f"pull {pid:2d} {names[pid][:24]:24s} reference enemies {sizes[pid]:2d}, spawns paired {len(g):2d}, centre ({cx:.1f}, {cy:.1f}), "
          f"span {span:.0f} yd, worst pair {max(d for _, _, d in g):.1f} yd: " + ", ".join(f"{n} x{c}" for n, c in sorted(by.items())))
    print("    spawns " + ",".join(str(s[0]) for s, _, _ in sorted(g, key=lambda t: t[0][0])))
print(f"unpaired reference enemies: {len(pts) - len(used_r)} ("
      + ", ".join(sorted({f'{q[5]}' for j, q in enumerate(pts) if j not in used_r})) + ")")
