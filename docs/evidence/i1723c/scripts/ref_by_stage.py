#!/usr/bin/env python3
"""Retail reference kill (Qd8PDF6ZC7MtLWXG#22) damage taken per ability per boss stage, from the cached
`wcl-ref events --json --offline`. Stages use the script's boundaries: Stage One until the Ritual of Awakening
cast (55.5 s), the Intermission until both Echoes die (131.9 s), Stage Two to the kill (192.0 s).
Usage: ref_by_stage.py <ROOT> [ability ...]"""
import json, subprocess, sys
root = sys.argv[1]
ABIL = [int(a) for a in sys.argv[2:]] or [1288772, 1292034, 1288554, 1294933, 1292315, 1289855, 1295085, 1, 1294846,
                                           1307939, 1284109, 1287434, 1294729, 1290390, 1292899]
STAGES = [("Stage One", 0.0, 55.5), ("Intermission", 55.5, 131.9), ("Stage Two", 131.9, 192.0)]
# One query per ability: a query of several abilities returns a truncated event list.
names, ev = {}, []
for a in ABIL:
    out = subprocess.run([f"{root}/tools/wcl-ref/wcl-ref", "events", "3470", "--difficulty", "raid-finder", "--ability",
                          str(a), "--type", "damage", "--json"], capture_output=True, text=True, check=True)
    d = json.loads(out.stdout)
    names.update({int(k): v for k, v in (d.get("ability_names") or {}).items()})
    # damage taken: a player target ("Class-Spec#actor"), a source that is not a player
    ev += [e for e in d["kills"][0]["events"] if "#" in e["target"] and "#" not in e["source"]]
tot = {}
for e in ev:
    a = e["ability"]
    amt = (e.get("amount") or 0) + (e.get("absorbed") or 0)
    for i, (_, lo, hi) in enumerate(STAGES):
        if lo <= e["t_s"] < hi:
            tot.setdefault(a, [0, 0, 0])[i] += amt
            break
print(f"{'spell':>8}  {'ability':24}" + "".join(f"{s[0]+' k/s':>18}" for s in STAGES) + f"{'kill k/s':>10}")
for a in sorted(tot, key=lambda x: -sum(tot[x])):
    row = tot[a]
    print(f"{a:>8}  {names.get(a, '?')[:24]:24}" + "".join(f"{row[i] / (hi - lo) / 1000:18.1f}" for i, (_, lo, hi) in enumerate(STAGES))
          + f"{sum(row) / 192.0 / 1000:10.1f}")
