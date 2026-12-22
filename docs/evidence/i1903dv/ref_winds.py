#!/usr/bin/env python3
"""Harsh Winds 1252825 against Sheltered 1233904 and Harsh Winter 1309964 in the reference logs: ref_winds.py WINDS_DIR (wcl-ref events json)"""
import collections, glob, json, statistics as st, sys
gap = []; hw = []
for f in sorted(glob.glob(sys.argv[1] + "/*.json")):
    ev = json.load(open(f))["kills"][0]["events"]; on = {}; iv = collections.defaultdict(list)
    for e in ev:
        k = (e["ability"], e["target"])
        if e["type"] == "applydebuff": on[k] = e["t_s"]
        elif e["type"] == "removedebuff" and k in on: iv[k].append((on.pop(k), e["t_s"]))
    first = min((a for (s, _), v in iv.items() if s == 1252825 for a, _ in v), default=None)
    # Sheltered's end -> the next Harsh Winds of that player, and Harsh Winds' end -> the next Sheltered, while a wind blows
    for (s, p), v in iv.items():
        if s != 1233904: continue
        for a, b in v:
            n = [x for x, _ in iv.get((1252825, p), []) if abs(x - b) < 1.5]
            if n: gap.append(round(min(n, key=lambda x: abs(x - b)) - b, 2))
    sq = [(p, a, b) for (s, p), v in iv.items() if s == 1309964 for a, b in v]
    if not sq: continue
    a0, b0 = min(a for _, a, _ in sq), max(b for _, _, b in sq)
    base = first if first else None
    print(f.split("/")[-1], "Harsh Winter on players %.1f-%.1f" % (a0, b0), "wind starts" , [round(base + 50 * i, 1) for i in range(0, 8) if base and base + 50 * i < b0 + 60] if base else "no wind ever hit anyone",
          "winds inside the ring:", [(p[:9], round(x, 1), round(y - x, 1)) for (s, p), v in iv.items() if s == 1252825 for x, y in v if any(q == p and a < x < b for q, a, b in sq)],
          "last wind on anyone %.1f" % max((y for (s, _), v in iv.items() if s == 1252825 for _, y in v), default=0),
          "in the ring over the wind windows:", [(p[:9], round(max(a, base + 50 * i), 1), round(min(b, base + 50 * i + 10), 1)) for p, a, b in sq for i in range(1, 8) if base and min(b, base + 50 * i + 10) - max(a, base + 50 * i) > 2][:12])
print("Sheltered's removal -> Harsh Winds applied, s:", sorted(gap), "median", st.median(gap))
