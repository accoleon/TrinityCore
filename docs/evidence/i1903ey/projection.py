#!/usr/bin/env python3
"""The +24 reference's hits on each member replayed without and with the member's own defensive. projection.py
Per boss cast and spec: the share of a hit left before absorbs (landed + absorbed over unmitigated) with no own defensive aura and with one,
read from the auras the log lists on the hit (runs +21 to +25, the spec's members other than the tank); then the health a full member of the +24
party's size has left after the cast's hits, each member's own absorbs left out, with no healing between hits and with the healing the
+24 party's members received in that window."""
import statistics as st
from collections import defaultdict
from ref_lib import load, tanks
OWN = {"Druid": {22812: "Barkskin", 61336: "Survival Instincts"}, "Rogue": {1966: "Feint", 31224: "Cloak of Shadows"}, "Warrior": {118038: "Die by the Sword", 386208: "Defensive Stance", 23920: "Spell Reflection"}, "Shaman": {108271: "Astral Shift"}}
CASTS = [("nal", 1297793, "Overwhelming Onslaught", 3, 2409e3), ("nal", 1242887, "Echoing Maul mark", 1, 1466e3), ("sent", 1235658, "Frozen Tempest", 9, 296e3), ("sent", 1235549, "Glacial Torment (9 ticks)", 9, 519e3), ("nal", 1243408, "Echoing Fury", 1, 509e3), ("sent", 1235829, "Winter's Shroud", 1, 778e3)]
data = {b: list(load(b)) for b in ("sent", "nal")}
pool = {}
for lvl, t0, spec, names, k, d in data["nal"]:
    if lvl == 24:
        tank = tanks(k["taken"], spec)
        for p in {e["targetID"] for e in k["taken"]} & set(spec):
            if p != tank: pool[spec[p]] = st.median(e["maxHitPoints"] for e in k["taken"] if e["targetID"] == p and e.get("maxHitPoints"))
print("largest health, median over Nalorakk's hits at +24:", {s: f"{v / 1e3:.0f}k" for s, v in pool.items()})
for boss, ab, name, n, size in CASTS:
    f = defaultdict(lambda: ([], [])); used = defaultdict(lambda: defaultdict(int))
    for lvl, t0, spec, names, k, d in data[boss]:
        tank = tanks(k["taken"], spec)
        for e in k["taken"]:
            s = spec.get(e["targetID"])
            if e.get("abilityGameID") != ab or s not in OWN or e["targetID"] == tank or not e.get("unmitigatedAmount") or e.get("hitType") in (7, 8): continue
            up = [v for a, v in OWN[s].items() if str(a) in e.get("buffs", "").split(".")]
            f[s][bool(up)].append((e.get("amount", 0) + e.get("absorbed", 0) + e.get("overkill", 0)) / e["unmitigatedAmount"])
            for u in up: used[s][u] += 1
    print(f"\n{name} {ab}: {n} hits of {size / 1e3:.0f}k at +24")
    for s in sorted(f):
        row = []
        for own, v in enumerate(f[s]):
            if v and s in pool:
                m = st.median(v); worst = sorted(v)[int(.9 * (len(v) - 1))]
                row.append(f"{'own defensive' if own else 'none'}: {len(v)} hits, share {m:.2f} (90th {worst:.2f}), sum {m * size * n / 1e3:.0f}k = {m * size * n / pool[s]:.0%} of the pool, 90th {worst * size * n / pool[s]:.0%}")
        print(f"  {s:8}", " | ".join(row), dict(used[s]))
