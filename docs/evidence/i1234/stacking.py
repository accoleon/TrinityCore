#!/usr/bin/env python3
"""Item 1234 stacking/follow tallies from a slice's bot event log (read-only), map 2825.

Usage: stacking.py <bots-events.sqlite> [--since-ms T]
  * per instance: the bot -> instance map is each bot's latest Group row instance_id (payload) before the event;
  * Group.follow.unstick rows and Group.lead.regroup gave_up rows (hold, straggler), the unstick rows within 10 yd of
    (4234.1,-5565.9);
  * out-of-combat holding stretches: consecutive Group.lead.regroup holding rows naming one straggler, standing, > 30 s;
  * Combat.spacing.step_aside starts (phase absent), excluding the 15 s after the bot's Group.run.enter;
  * Group.follow.stop arrived rows: count, anchor_los false share, nearest_yd < 0.1 / < 0.3, tier counts;
  * Travel.navlink.approach walking rows: pairwise distances of the members' points per link per instance (within 60 s);
  * fights: Combat.damage rows (done+taken) of party members, 250 ms buckets per instance, pairs under 0.05 yd.
"""
import json, math, sqlite3, sys, bisect
from collections import defaultdict

db = sys.argv[1]
since = int(sys.argv[sys.argv.index("--since-ms") + 1]) if "--since-ms" in sys.argv else 0
con = sqlite3.connect(f"file:{db}?mode=ro", uri=True)
con.row_factory = sqlite3.Row
names = {r["guid"]: r["name"] for r in con.execute("SELECT guid, name FROM bot")}

inst = defaultdict(list)  # guid -> [(t, instance_id)]
enter = defaultdict(list)
for r in con.execute("SELECT t, guid, feature, type, payload FROM event WHERE subsystem='Group' AND t>=? AND map=2825 ORDER BY t", (since,)):
    p = json.loads(r["payload"])
    if p.get("instance_id"):
        inst[r["guid"]].append((r["t"], p["instance_id"]))
    if r["feature"] == "run" and r["type"] == "enter":
        enter[r["guid"]].append(r["t"])
inst_t = {g: [t for t, _ in v] for g, v in inst.items()}

def inst_of(g, t):
    ts = inst_t.get(g)
    if not ts:
        return None
    i = bisect.bisect_right(ts, t) - 1
    return inst[g][i][1] if i >= 0 else inst[g][0][1]

def rows(where, args=()):
    return con.execute(f"SELECT t, guid, x, y, z, subsystem, feature, type, payload FROM event WHERE t>=? AND map=2825 AND {where} ORDER BY t", (since,) + args)

print("## Group.follow.unstick")
n = near = 0
for r in rows("subsystem='Group' AND feature='follow' AND type='unstick'"):
    n += 1
    d = math.hypot(r["x"] - 4234.1, r["y"] - -5565.9)
    near += d <= 10
    print(f"  {names.get(r['guid'])} inst {inst_of(r['guid'], r['t'])} at ({r['x']:.1f},{r['y']:.1f}) {r['payload'][:200]}")
print(f"unstick rows {n}, within 10 yd of (4234.1,-5565.9): {near}")

print("## regroup gave_up")
g = 0
for r in rows("subsystem='Group' AND feature='lead' AND type='regroup'"):
    p = json.loads(r["payload"])
    if p.get("result") == "gave_up":
        g += 1
        print("  ", p)
print(f"gave_up rows {g}")

print("## ooc holding stretches over 30 s (one straggler, consecutive holding rows)")
stretch = {}
long_ = []
for r in rows("subsystem='Group' AND feature='lead' AND type='regroup'"):
    p = json.loads(r["payload"]); key = (p.get("group"), p.get("instance_id"))
    if p.get("result") == "holding" and p.get("hold") == "walk":
        who = p.get("why", "").split("'")[1] if "'" in p.get("why", "") else p.get("why")
        s = stretch.get(key)
        if s and s[0] == who and r["t"] - s[2] <= 20000:
            stretch[key] = (who, s[1], r["t"], p)
        else:
            if s and s[2] - s[1] > 30000:
                long_.append((key, s[0], (s[2] - s[1]) / 1000, s[3]))
            stretch[key] = (who, r["t"], r["t"], p)
    else:
        s = stretch.pop(key, None)
        if s and s[2] - s[1] > 30000:
            long_.append((key, s[0], (s[2] - s[1]) / 1000, s[3]))
for key, s in stretch.items():
    if s[2] - s[1] > 30000:
        long_.append((key, s[0], (s[2] - s[1]) / 1000, s[3]))
for l in long_:
    print("  ", l[0], l[1], f"{l[2]:.0f}s", {k: l[3].get(k) for k in ('straggler_x', 'straggler_y', 'straggler_standing', 'straggler_motion', 'why')})
print(f"stretches over 30 s: {len(long_)}")

print("## step_aside starts (ooc, 15 s after enter excluded)")
sa = ex = 0
for r in rows("subsystem='Combat' AND feature='spacing' AND type='step_aside'"):
    p = json.loads(r["payload"])
    if p.get("phase") not in (None, "start"):
        continue
    if any(0 <= r["t"] - t <= 15000 for t in enter.get(r["guid"], [])):
        ex += 1; continue
    sa += 1
print(f"step_aside starts {sa} (excluded after enter {ex})")

print("## follow stops")
arr = losf = n01 = n03 = 0
tiers = defaultdict(int); fails = defaultdict(int); frm = defaultdict(int); lostwhy = []
for r in rows("subsystem='Group' AND feature='follow' AND type='stop'"):
    p = json.loads(r["payload"])
    if p.get("phase") != "arrived":
        continue
    arr += 1; tiers[p.get("tier")] += 1; frm[p.get("from")] += 1; fails[p.get("last_fail")] += 1
    if not p.get("anchor_los"):
        losf += 1; lostwhy.append((p.get("from"), p.get("tier"), round(p.get("anchor_yd", 0), 1)))
    if 0 <= p.get("nearest_yd", 9) < 0.1: n01 += 1
    if 0 <= p.get("nearest_yd", 9) < 0.3: n03 += 1
print(f"arrived {arr}; anchor_los false {losf} ({100.0 * losf / max(arr, 1):.2f}%); nearest member < 0.1 yd {n01}, < 0.3 yd {n03}")
print(f"  tiers {dict(tiers)}; from {dict(frm)}; last_fail before arrival {dict(fails)}")
print(f"  out-of-sight stops (from, tier, anchor_yd): {lostwhy[:20]}")
none = sum(1 for r in rows("subsystem='Group' AND feature='follow' AND type='stop'") if json.loads(r["payload"]).get("phase") == "none")
print(f"  none rows {none}")

print("## nav-link approach points (pairwise per link per instance within 60 s)")
pts = defaultdict(list)
for r in rows("subsystem='Travel' AND feature='navlink' AND type='approach'"):
    p = json.loads(r["payload"])
    if p.get("result") == "walking" and "point_x" in p:
        pts[(inst_of(r["guid"], r["t"]), p["link"])].append((r["t"], r["guid"], p["point_x"], p["point_y"]))
allp = []
for key, v in sorted(pts.items(), key=lambda kv: str(kv[0])):
    ds = []
    for i in range(len(v)):
        for j in range(i + 1, len(v)):
            if v[i][1] != v[j][1] and abs(v[i][0] - v[j][0]) <= 60000:
                ds.append(math.hypot(v[i][2] - v[j][2], v[i][3] - v[j][3]))
    allp += ds
    print(f"  inst {key[0]} link {key[1]}: {len(v)} points, pair yd {sorted(round(d, 2) for d in ds)}")
if allp:
    print(f"  all pairs {len(allp)}, min {min(allp):.2f}, under 0.1: {sum(d < 0.1 for d in allp)}")

print("## fights: member pairs under 0.05 yd, 250 ms buckets of damage-event positions, per instance")
buckets = defaultdict(dict)
for r in rows("subsystem='Combat' AND feature='damage'"):
    i = inst_of(r["guid"], r["t"])
    if i is None or r["x"] is None:
        continue
    buckets[(i, r["t"] // 250)][r["guid"]] = (r["x"], r["y"])
pairs = close = 0; who = defaultdict(int)
for key, m in buckets.items():
    gs = list(m)
    for a in range(len(gs)):
        for b in range(a + 1, len(gs)):
            pairs += 1
            if math.hypot(m[gs[a]][0] - m[gs[b]][0], m[gs[a]][1] - m[gs[b]][1]) < 0.05:
                close += 1; who[tuple(sorted((names.get(gs[a]), names.get(gs[b]))))] += 1
print(f"pairs {pairs}, under 0.05 yd {close}; {dict(sorted(who.items(), key=lambda kv: -kv[1])[:10])}")
