#!/usr/bin/env python3
"""Around each retail Spoiled Supplies channel and bellow: each member's health (share of maximum) before the hit, its hits, its own casts.
usage: ref_low.py kills.json RUN [supplies|bellow]"""
import collections, json, sys
kills = {k["run"]: k for k in json.load(open(sys.argv[1]))}
k = kills[int(sys.argv[2])]; what = sys.argv[3] if len(sys.argv) > 3 else "supplies"
ids = {"supplies": (1234233,), "bellow": (1234681, 1235125)}[what]
def hp(pid, t):
    v = [r for r in k["pos"].get(f"{pid}.0", []) if r[0] <= t and r[5]]
    return (v[-1][4] / v[-1][5], t - v[-1][0], v[-1][5]) if v else (0, 99, 0)
print("health rows per member", {k["players"][p.split('.')[0]].split('-')[1]: len(v) for p, v in k["pos"].items() if p.split('.')[0] in k["players"]})
for c in [e for e in k["ecasts"] if e["abilityGameID"] in ids and e["type"] == "cast"]:
    a, b = c["t"] - 4, c["t"] + (9 if what == "supplies" else 12)
    print(f"-- {what} at {c['t']:.1f}")
    for pid, spec in k["players"].items():
        hits = [e for e in k["taken"] if str(e["targetID"]) == pid and c["t"] <= e["t"] <= b and e["type"] == "damage"]
        line = []
        for e in hits:
            if e.get("amount", 0) + e.get("absorbed", 0) < 200000: continue
            h = hp(pid, e["t"] + 0.001)
            line.append(f"{e['t'] - c['t']:.1f}:{(e.get('amount', 0)) / 1e3:.0f}k(+{e.get('absorbed', 0) / 1e3:.0f}a) hp {h[0]:.0%}")
        rows = [r for r in k["pos"].get(f"{pid}.0", []) if c["t"] <= r[0] <= b and r[5]]
        low = min((r[4] / r[5] for r in rows), default=0)
        casts = [f"{e['t'] - c['t']:+.1f} {k['abilities'].get(str(e['abilityGameID']), e['abilityGameID'])}" for e in k["pcasts"] if str(e["sourceID"]) == pid and a <= e["t"] <= b and e["type"] == "cast"]
        print(f"  {spec.split('-')[1][:9]:9s} low {low:4.0%} | {'; '.join(line)}\n      {', '.join(casts)[:420]}")
