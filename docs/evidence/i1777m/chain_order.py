#!/usr/bin/env python3
"""Order each chained pull's spawns by the Mythic+ reference's first-hit order and check the walk it costs.

Pairing (spawn level, den_ref.py's rule): each candidate spawn (the chain spawns and every spawn the window's parties killed)
is paired one to one with the nearest still-free reference enemy of the same entry, shortest distances first (reference
position: its first damage event, Warcraft Logs x = -game Y x 100, y = game X x 100; ours: the creature spawn row).
A spawn's reference first hit is the paired enemy's first hit on the log clock (its pull's start + first_hit_s).

Order: a chain's spawns by that first hit; a spawn with no paired enemy comes right after the ordered spawn nearest to it.

Walk (2D, yd, straight lines between spawn positions; a spawn within 10 yd of one already passed is reached with it):
  ours_nearest  from the chain's begin point (the window's `Group.pull.chain` begin row) to the nearest unreached spawn
  ours_ordinal  from the begin point through the spawns in the new order
  reference     from the previous reference pull's last first-hit position through the chain's paired enemies' first-hit
                positions in time order (the reference's own route into and through the pull)
The new order is written when ours_ordinal <= reference; else the chain keeps the nearest-first order from its begin point.

Usage: chain_order.py <ref.json> <spawns.tsv> <pull-lines.guide> <bots-events.sqlite> <since ms> [--add CHAIN:S,S...]
       [--drop S,...] [--out-guide F] [--out-sql F]"""
import json, math, sqlite3, sys

args = sys.argv[1:]
ref = json.load(open(args[0]))
pos = {}
for line in open(args[1]):
    a = line.rstrip("\n").split("\t")
    if a[0].isdigit():
        pos[int(a[0])] = (int(a[1]), float(a[2]), float(a[3]))
chains, labels = {}, {}
for line in open(args[2]):
    if line.startswith("pull "):
        head, _, label = line.partition("|")
        f = head.split()
        chains[int(f[1])] = [int(s) for s in f[3].split(",")]
        labels[int(f[1])] = label.strip()
db = sqlite3.connect(f"file:{args[3]}?mode=ro", uri=True)
since = int(args[4])
for i, a in enumerate(args):
    if a == "--add":
        c, s = args[i + 1].split(":")
        chains.setdefault(int(c), []).extend(int(x) for x in s.split(","))
    if a == "--drop":
        for c in chains:
            chains[c] = [x for x in chains[c] if str(x) not in args[i + 1].split(",")]
out_guide = args[args.index("--out-guide") + 1] if "--out-guide" in args else None
out_sql = args[args.index("--out-sql") + 1] if "--out-sql" in args else None
BOSSES = {241812, 244100, 246404}
REACH = 10.0

# reference enemies: one record per (actor, instance), absolute first hit
enemies = {}
for p in ref["pulls"]:
    if p["boss"]:
        continue
    for e in p["enemies"]:
        if e["entry"] in BOSSES or e["x"] is None or e["first_hit_s"] is None:
            continue
        k = (e["actor"], e["instance"])
        t = p["start_ms"] / 1000.0 + e["first_hit_s"]
        home = enemies.get(k)
        if home is None or (e["death_s"] is not None and home["death"] is None):
            enemies[k] = dict(entry=e["entry"], gx=e["y"] / 100.0, gy=-e["x"] / 100.0, t=t, pull=p["id"],
                              death=e["death_s"], name=e["name"])
        else:
            home["t"] = min(home["t"], t)

killed = {r[0] for r in db.execute(
    "select distinct json_extract(payload,'$.spawn_id') from event where t>=? and subsystem='Group' and feature='pull' "
    "and type='kill'", (since,)) if r[0]}
cand = sorted((set(killed) | {s for v in chains.values() for s in v}) & set(pos))
pairs = sorted((math.hypot(e["gx"] - pos[s][1], e["gy"] - pos[s][2]), s, k)
               for s in cand for k, e in enemies.items() if e["entry"] == pos[s][0])
paired, used = {}, set()
for d, s, k in pairs:
    if s in paired or k in used:
        continue
    paired[s] = (k, d)
    used.add(k)

begin = {}
for (payload,) in db.execute("select payload from event where t>=? and subsystem='Group' and feature='pull' and type='chain' "
                             "order by t", (since,)):
    p = json.loads(payload)
    if p.get("result") == "begin" and p.get("chain") not in begin:
        begin[p["chain"]] = (p["x"], p["y"])


def walk(start, order):
    at, total, reached = start, 0.0, set()
    for s in order:
        if s in reached:
            continue
        xy = pos[s][1:]
        total += math.dist(at, xy)
        at = xy
        reached.update(o for o in order if math.dist(pos[o][1:], xy) <= REACH)
    return total


def nearest_order(start, spawns):
    left, at, out = list(spawns), start, []
    while left:
        s = min(left, key=lambda o: math.dist(at, pos[o][1:]))
        out.append(s)
        left.remove(s)
        at = pos[s][1:]
    return out


pull_last = {}   # reference pull -> (time, position) of its last first hit
for k, e in enemies.items():
    if e["pull"] not in pull_last or e["t"] > pull_last[e["pull"]][0]:
        pull_last[e["pull"]] = (e["t"], (e["gx"], e["gy"]))

result = {}
print(f"{'chain':>5s} {'n':>3s} {'paired':>6s} {'begin':>14s} {'nearest':>8s} {'ordinal':>8s} {'ref':>7s} {'ref in':>7s}  order")
for c in sorted(chains):
    sp = [s for s in chains[c] if s in pos]
    withref = sorted((s for s in sp if s in paired), key=lambda s: (enemies[paired[s][0]]["t"], s))
    rest = [s for s in sp if s not in paired]
    order = list(withref) if withref else nearest_order(pos[rest[0]][1:], rest[:1])
    for s in rest:   # an unpaired spawn comes right after the ordered spawn nearest to it (its pack is pulled with it)
        if s in order:
            continue
        at = min(order, key=lambda o: math.dist(pos[o][1:], pos[s][1:]))
        order.insert(order.index(at) + 1, s)
    b = begin.get(c, pos[order[0]][1:])
    near = nearest_order(b, sp)
    w_near, w_ord = walk(b, near), walk(b, order)
    route = [enemies[paired[s][0]] for s in withref]
    pulls = sorted({e["pull"] for e in route})
    inside = sum(math.dist((a["gx"], a["gy"]), (z["gx"], z["gy"])) for a, z in zip(route, route[1:]))
    prev = max((v for p, v in pull_last.items() if v[0] < (route[0]["t"] if route else 0)), default=None)
    approach = math.dist(prev[1], (route[0]["gx"], route[0]["gy"])) if prev and route else 0.0
    w_ref = inside + approach
    keep = w_ord <= w_ref
    result[c] = order if keep else near
    print(f"{c:5d} {len(sp):3d} {len(withref):6d} ({b[0]:5.0f},{b[1]:6.0f}) {w_near:8.0f} {w_ord:8.0f} {w_ref:7.0f} {inside:7.0f}  "
          f"{'reference' if keep else 'nearest'} (reference pulls {pulls})")
    for i, s in enumerate(result[c]):
        e = enemies[paired[s][0]] if s in paired else None
        print(f"        {i:2d} {s} {pos[s][0]} ({pos[s][1]:.0f},{pos[s][2]:.0f}) "
              + (f"ref pull {e['pull']} first {e['t'] - next(p['start_ms'] for p in ref['pulls'] if p['id'] == e['pull']) / 1000.0:6.1f} s "
                 f"pair {paired[s][1]:.1f} yd" if e else "no reference pair"))

if out_guide:
    with open(out_guide, "w") as f:
        f.write("# `pull` lines for dungeon_guides/den-of-nalorakk.guide: the spawn order inside each line is the gather order\n"
                "# (bot_dungeon_pull_chain.ordinal), the reference's first-hit order where its walk is no longer than the\n"
                "# reference's own route (chain_order.py), else nearest first from the chain's begin point.\n\n")
        for c in sorted(result):
            f.write(f"pull {c} spawn {','.join(map(str, result[c]))} | {labels.get(c, f'chain {c}')}\n")
if out_sql:
    rows = [f"(2825, {c}, {i}, {s}, {pos[s][0]})" for c in sorted(result) for i, s in enumerate(result[c])]
    open(out_sql, "w").write(",\n".join(rows) + ";\n")
