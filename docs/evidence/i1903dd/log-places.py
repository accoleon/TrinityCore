#!/usr/bin/env -S uv run --quiet --script
# /// script
# requires-python = ">=3.12"
# dependencies = ["click>=8.5,<9"]
# ///
"""Where the logs' tanks fight each gather of their own route: the median place per 10 s from the gather's first hit to the party's last blow
before the next pull's first hit, and the place held longest (the most seconds within 6 yd), its median. Source: `RefFight.positions()`.
usage: log-places.py GUIDE [--json OUT]"""
import importlib.machinery, importlib.util, json, math, re, statistics as S, sys
from collections import defaultdict
R = "/home/accoleon/wowmidnight"
sys.path.insert(0, R + "/tools/mplus-compare")
ld = importlib.machinery.SourceFileLoader("mc", R + "/tools/mplus-compare/mplus-compare")
mc = importlib.util.module_from_spec(importlib.util.spec_from_loader("mc", ld)); sys.modules["mc"] = mc; ld.exec_module(mc)
RUNS = {"blood": "26968381", "wide": "22980036"}
guide = open(sys.argv[1]).read().splitlines()
chains, pulls, routes = {}, defaultdict(dict), {}
for l in guide:
    if m := re.match(r"pull (\d+) of (\S+) spawn (\S+)", l):
        chains[int(m[1])] = (m[2], {int(s) for s in m[3].split(",")})
    elif m := re.match(r"route keystone/(\S+) (\d+) spawn (\S+).*?reference first hit (\d+)", l):
        pulls[m[1]][int(m[2])] = ({int(s) for s in m[3].split(",")}, int(m[4]))
cache = mc.WclCache(mc.runtime_root() / "cache" / "warcraftlogs")
out, refs = {}, {}
for ch, (route, spawns) in sorted(chains.items()):
    run = RUNS.get(route) or route.removeprefix("log-")
    if not run.isdigit() or not pulls[route]:
        continue
    try:
        if route not in refs:
            ref = mc.resolve_ref(run, cache)
            tank = next(a for a, p in ref.players().items() if p["role"] == "tank")
            blows = sorted(ref.fs(e["timestamp"]) for e in ref.events("DamageDone", "Friendlies", check=False))
            refs[route] = (ref, tank, blows)
    except (mc.Fail, StopIteration) as e:
        print(ch, route, "no log data:", e); refs[route] = None
    if not refs[route]:
        continue
    ref, tank, blows = refs[route]
    own = [t for sp, t in pulls[route].values() if sp & spawns]
    if not own:
        continue
    after = [t for sp, t in pulls[route].values() if not sp & spawns and t > max(own)]
    lo, nxt = min(own), min(after, default=max(own) + 100)
    # the fight ends at the last blow before the first pause of 6 s after the last of its pulls' first hits
    hi = max(own)
    for b in blows:
        if hi <= b < nxt:
            if b - hi > 6 and hi > max(own) + 15:
                break
            hi = b
    pos = [(t, y, -x) for t, x, y, *_ in ref.positions().get(f"{tank}.0", []) if lo <= t <= hi] or \
          [(t, y, -x) for k, v in ref.positions().items() if k.split(".")[0] == str(tank) for t, x, y, *_ in v if lo <= t <= hi]
    sec = {}
    for t, x, y in pos:
        sec.setdefault(int(t), []).append((x, y))
    sec = {t: (S.median(p[0] for p in v), S.median(p[1] for p in v)) for t, v in sec.items()}
    if not sec:
        print(ch, route, "no positions"); continue
    best = max(sec.values(), key=lambda c: sum(math.dist(c, p) <= 6 for p in sec.values()))
    held = {t: p for t, p in sec.items() if math.dist(best, p) <= 6}
    place = (round(S.median(p[0] for p in held.values()), 1), round(S.median(p[1] for p in held.values()), 1))
    ts = sorted(held)
    # the longest stretch of it with no more than 12 s elsewhere
    runs, cur = [], [ts[0]]
    for t in ts[1:]:
        if t - cur[-1] > 12:
            runs.append(cur); cur = []
        cur.append(t)
    runs.append(cur)
    long = max(runs, key=len)
    tens = []
    for a in range(int(lo) // 10 * 10, int(hi) + 1, 10):
        v = [p for t, p in sec.items() if a <= t < a + 10]
        if v:
            tens.append((a, round(S.median(p[0] for p in v)), round(S.median(p[1] for p in v))))
    out[ch] = {"route": route, "run": run, "x": place[0], "y": place[1], "from": long[0], "to": long[-1], "held_s": len(held), "seen_s": len(sec), "first_hit": lo, "end": round(hi), "tens": tens}
    print(f"{ch} {route} {run} place ({place[0]}, {place[1]}) from {long[0]} to {long[-1]} s, held {len(held)} of {len(sec)} s seen; first hit {lo}, end {hi:.0f}")
    print("   " + " ".join(f"{a}:({x},{y})" for a, x, y in tens))
if "--json" in sys.argv:
    json.dump(out, open(sys.argv[sys.argv.index("--json") + 1], "w"), indent=0)
