"""Retail Noxious Slick layout: per raid finder fight, each victim's position at its debuff application (nearest position
sample of that player within 1.5 s) and every slick tick's position; the players standing at formation and not hit."""
import json, sys, bisect, collections
d = json.load(open(sys.argv[1]))
def P(e): return (e["y"] / 100.0, e["x"] / 100.0)   # server x, y (Warcraft Logs swaps them)
allrows = []
for f in d:
    t0 = f["t0"]; T = lambda ts: (ts - t0) / 1000.0
    track = collections.defaultdict(list)
    for e in f["dmg"]:
        if e.get("x") is None or e.get("resourceActor") != 2: continue
        track[e["targetID"]].append((T(e["timestamp"]), *P(e)))
    for k in track: track[k].sort()
    def pos_at(pid, t, win=1.5):
        tr = track.get(pid, [])
        best = None
        for s in tr:
            if abs(s[0] - t) <= win and (best is None or abs(s[0] - t) < abs(best[0] - t)): best = s
        return best
    apps = [e for e in f["slick_debuffs"] if e["type"] == "applydebuff"]
    first = min((T(e["timestamp"]) for e in apps), default=None)
    print(f"== {f['code']}#{f['fight']}  first slick {first}")
    for e in apps:
        t = T(e["timestamp"]); p = pos_at(e["targetID"], t)
        print(f"   apply {t:7.2f} src {e['sourceID']} tgt {e['targetID']:3d} pos {'(%.1f, %.1f) dt %+.2f' % (p[1], p[2], p[0]-t) if p else '-'}")
        allrows.append({"fight": f"{f['code']}#{f['fight']}", "kind": "apply", "t": t, "src": e["sourceID"], "tgt": e["targetID"], "x": p[1] if p else None, "y": p[2] if p else None, "dt": (p[0]-t) if p else None})
    ticks = [e for e in f["dmg"] if e.get("abilityGameID") == 1309471 and e.get("x") is not None]
    for e in ticks:
        x, y = P(e)
        allrows.append({"fight": f"{f['code']}#{f['fight']}", "kind": "tick", "t": T(e["timestamp"]), "src": e["sourceID"], "tgt": e["targetID"], "x": x, "y": y})
    print("   ticks:", " ".join(f"{T(e['timestamp']):.1f}:{e['targetID']}@({P(e)[0]:.0f},{P(e)[1]:.0f})" for e in ticks[:60]))
    # players at formation not hit within 1 s of it
    if first:
        hit = {e["targetID"] for e in apps if T(e["timestamp"]) <= first + 1.0}
        near = []
        for pid in track:
            p = pos_at(pid, first, 1.0)
            if p: near.append((pid, p[1], p[2], pid in hit))
        print(f"   at formation ({first:.2f}+-1 s): {len(near)} players with a sample; hit {sorted(hit)}")
        print("     ", " ".join(f"{'*' if h else ''}{pid}({x:.0f},{y:.0f})" for pid, x, y, h in sorted(near, key=lambda r: r[1])))
        for pid, x, y, h in near:
            allrows.append({"fight": f"{f['code']}#{f['fight']}", "kind": "formation", "t": first, "tgt": pid, "x": x, "y": y, "hit": h})
json.dump(allrows, open(sys.argv[2], "w"))
