#!/usr/bin/env python3
"""effigies.py: Starvation Effigies 245567 before The Hoardmonger: seconds alive, finished casts of 1238801, and the tank's lowest maximum health per stand."""
import lib, collections, statistics as st
for lv in ("t", "u"):
    life = []; fin = 0; beg = 0; low = []; unk = 0
    for s in lib.PARTIES:
        if s[0] != lv: continue
        P = lib.Party(s); E = {}
        for a, g, k, x, y, q in P.ev:
            if k.startswith("timeline/enemy_cast") and q.get("spell") == 1238801 and 0 < a < P.hoard:
                if k.endswith("begin"): beg += 1; E.setdefault(q["caster_guid"], a)
                else: fin += 1
        for m, q in P.mob.items():
            if q[3] == 245567 and 0 < q[0] < P.hoard:
                if q[5]: life.append(q[5] - q[0])
                else: unk += 1
        g = P.gid["Tank"]; med = st.median([m for *_, m in P.hp[g]]); low.append(f"{s} {min(m for a, _, _, m in P.hp[g] if 0 < a < P.hoard)/med:.0%}")
    print(f"+{20 if lv=='t' else 24}: casts begun {beg}, finished {fin}; Effigies killed {len(life)}, first hit to death {st.median(life):.1f} s (longest {max(life):.0f}); not killed {unk}; tank's lowest maximum health: {', '.join(low)}")
