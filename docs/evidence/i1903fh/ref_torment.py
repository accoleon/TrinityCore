#!/usr/bin/env python3
"""Glacial Torment in the five Sentinel logs: who carries it, the ticks each takes, how it ends (dispel spell and dispeller, or the aura's own removal)."""
import json
from collections import Counter, defaultdict
from lib import Fight
ab = {a["gameID"]: a["name"] for a in json.load(open("/home/accoleon/wowmidnight-runtime/evidence/i1903dv/pos/pos_24.json"))["abilities"]}
for lv in (21, 22, 23, 24, 25):
    f = Fight("sent", lv); on = {}; out = defaultdict(list); disp = {}; ids = {1235549, 1235548}
    ids |= {i for i, n in ab.items() if n == "Glacial Torment"}
    for e in f.ev["DispelsF"]:
        if e.get("extraAbilityGameID") in ids: disp[(e["targetID"], round(f.t(e), 1))] = (f.who(f.src(e["sourceID"])), ab.get(e["abilityGameID"], e["abilityGameID"]))
    for e in sorted(f.ev["DebuffsF"], key=lambda e: e["timestamp"]):
        if e.get("abilityGameID") not in ids or f.t(e) < 0 or e["targetID"] not in f.spec: continue
        m = e["targetID"]
        if e["type"] == "applydebuff": on[m] = f.t(e)
        elif e["type"] == "removedebuff" and m in on:
            t = f.t(e); d = [v for (q, x), v in disp.items() if q == m and abs(x - t) < .3]
            out[round(on[m])].append(f"{f.who(m)} {t - on.pop(m):.1f}s {d[0][0] + ':' + str(d[0][1]) if d else 'none'}")
    print(f"+{lv} tank {f.who(f.tank)}")
    for k, v in sorted(out.items()): print("   ", k, "; ".join(v))
