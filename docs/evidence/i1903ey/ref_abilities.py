#!/usr/bin/env python3
"""Per run and boss ability on the players: hits, unmitigated size, share absorbed / reduced / landed, the lowest health after a hit.
ref_abilities.py sent|nal [LO HI]"""
import sys, statistics as st
from collections import defaultdict
from ref_lib import load, tanks
boss = sys.argv[1]; lo, hi = (int(sys.argv[2]), int(sys.argv[3])) if len(sys.argv) > 3 else (21, 25)
for lvl, t0, spec, names, k, d in load(boss, lo, hi):
    tk = k["taken"]; tank = tanks(tk, spec); rows = defaultdict(list)
    end = max(e["timestamp"] for e in tk)
    print(f"\n+{lvl} length {(end - t0) / 1000:.0f} s, deaths {len(k['deaths'])}, party " + ", ".join(sorted({f"{spec[e['targetID']]}{'*' if e['targetID'] == tank else ''}#{e['targetID']}" for e in tk if e['targetID'] in spec})))
    for e in tk:
        if e["type"] != "damage" or e["targetID"] not in spec or e["timestamp"] < t0 - 500: continue
        a = e["abilityGameID"]
        rows[(a, "tank" if e["targetID"] == tank else "others")].append(e)
    for (a, who), es in sorted(rows.items(), key=lambda x: -sum(e.get("unmitigatedAmount", 0) for e in x[1])):
        un = [e.get("unmitigatedAmount", 0) for e in es if e.get("unmitigatedAmount")]
        tot = sum(un)
        if tot < 1e6: continue
        am = sum(e.get("amount", 0) for e in es); ab = sum(e.get("absorbed", 0) for e in es)
        low = min((e["hitPoints"] / e["maxHitPoints"] for e in es if e.get("maxHitPoints") and e.get("resourceActor") == 2), default=1)
        n = 1 if who == "tank" else 4
        print(f"  {a:8} {who:6} src {names.get(es[0].get('sourceID'), '?')[:20]:20} hits/member {len(es) / n:6.1f} unmit median {st.median(un) / 1e3:6.0f}k max {max(un) / 1e3:6.0f}k total {tot / 1e6:6.1f}M  reduced {1 - (am + ab) / tot:4.0%} absorbed {ab / tot:4.0%} landed {am / tot:4.0%} biggest landed {max(e.get('amount', 0) for e in es) / 1e3:5.0f}k lowest health {low:4.0%}")
