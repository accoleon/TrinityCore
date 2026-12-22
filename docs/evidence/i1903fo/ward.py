#!/usr/bin/env python3
"""Rumbling Ward 1296518 of the Terra Rumbler in the five Sentinel logs: up, how it ends, pulses 1296519, who strikes the Rumbler, the carried creatures' ends. REF_DIR as ../i1903fh/lib.py"""
import json, sys
from collections import Counter, defaultdict
sys.path.insert(0, "../i1903fh")
from lib import Fight
for lv in range(21, 26):
    f = Fight("sent", lv); R = {i for i, a in f.act.items() if a["name"] == "Terra Rumbler"}; key = lambda e, s: (e.get(s + "ID"), e.get(s + "Instance", 0))
    up, wards = {}, []
    for e in sorted(f.ev["BuffsE"], key=lambda e: e["timestamp"]):
        if e.get("abilityGameID") != 1296518: continue
        k = key(e, "target")
        if e["type"] == "applybuff": up[k] = (f.t(e), e.get("absorb"))
        elif e["type"] == "removebuff": s = up.pop(k, (None, None)); wards.append((s[0], f.t(e), s[1], e.get("absorb"), k))
    for k, s in up.items(): wards.append((s[0], None, s[1], None, k))
    casts = [round(f.t(e), 1) for e in f.ev["CastsE"] if e.get("abilityGameID") == 1296518 and e["type"] == "cast"]
    kicks = [(round(f.t(e), 1), f.who(f.src(e["sourceID"])), e["abilityGameID"]) for e in f.ev["InterruptsF"] + f.ev["DispelsF"] if e.get("targetID") in R]
    pulse = defaultdict(lambda: defaultdict(float)); n = Counter(); un = []
    for e in f.ev["DamageTakenF"]:
        if e.get("abilityGameID") == 1296519 and e.get("targetID") in f.spec and e["type"] == "damage":
            pulse[round(f.t(e))][f.who(e["targetID"])] = e.get("amount", 0) + e.get("absorbed", 0); n[f.who(e["targetID"])] += 1; un.append(e.get("unmitigatedAmount", 0))
    by = Counter(); inward = 0; ab = 0; last = {}; hits = defaultdict(int)
    for e in f.ev["DamageDoneF"]:
        if e.get("targetID") not in f.act or f.act[e["targetID"]]["type"] != "NPC" or e["type"] != "damage": continue
        nm = f.name(e["targetID"]); last[(nm, e.get("targetInstance", 0))] = f.t(e); hits[(nm, e.get("targetInstance", 0))] += 1
        if e["targetID"] in R:
            by[f.who(f.src(e["sourceID"]))] += e.get("amount", 0) + e.get("absorbed", 0); ab += e.get("absorbed", 0)
    named = Counter(f.who(f.src(e["sourceID"])) for e in f.ev["CastsF"] if e.get("targetID") in R and e["type"] == "cast")
    print(f"+{lv} {f.len:.0f}s ward casts {casts}; interrupts or dispels on it {kicks}")
    for a, b, x, y, k in sorted(wards, key=lambda w: w[0] or -99): print(f"    up {'before the window' if a is None else round(a, 1)} to {'end' if b is None else round(b, 1)}" + ("" if a is None or b is None else f" = {b - a:.1f} s"), f"shield at start {(x or 0) / 1e6:.1f}M left at the end {(y or 0) / 1e6:.1f}M")
    print(f"    pulses {len(pulse)}, unmitigated {min(un, default=0) / 1e3:.0f}-{max(un, default=0) / 1e3:.0f}k, landed or absorbed M", {m: round(sum(p[m] for p in pulse.values()) / 1e6, 1) for m in n}, "members hit per pulse", dict(Counter(len(p) for p in pulse.values())))
    print("    damage to it M", {m: round(v / 1e6, 1) for m, v in by.most_common()}, f"of it into the shield {ab / 1e6:.1f}; casts naming it", dict(named))
    print("    last hit s", {f"{a} {b}": round(t) for (a, b), t in sorted(last.items(), key=lambda q: q[1]) if a in ("Terra Rumbler", "Frostfang", "Frigid Mauler")})
