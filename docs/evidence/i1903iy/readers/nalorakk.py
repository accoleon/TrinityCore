"""nalorakk.py DB RUN: per Nalorakk pull of 200 s or more, each ability's hits per member and minute, median hit after damage reduction, absorbed and landed shares and biggest
landed hit, tank and others apart; the seconds of its casts."""
import sys
from statistics import median
from collections import defaultdict
from ours import load, role
for p in load(sys.argv[1], int(sys.argv[2]), "Nalorakk"):
    if p["len"] < 200: continue
    print(f"== {p['tag']} {p['result']} {p['len']:.0f} s; deaths {[(round(d[1]), role(p, d[0]), d[2], d[3]) for d in p['deaths']]}")
    H = defaultdict(list)
    for e in p["ev"]:
        if e[2] == "Combat.damage" and e[3] == "taken" and e[6].get("spell") in (1297793, 1297797, 1242887, 1243408, 1246847, 1255577):
            H[e[6]["spell"], role(p, e[1]) == "Brew"].append((e[0], e[1], e[6]))
    for (s, tank), v in sorted(H.items(), key=str):
        o = [x[2].get("original") or 0 for x in v]; a = sum(x[2].get('damage', 0) for x in v); ab = sum((x[2].get('absorbed') or 0) for x in v); t = sum(o) or 1
        n = 1 if tank else 4
        print(f"  {s} {'tank  ' if tank else 'others'} hits/member {len(v)/n:5.1f}  original median {median(o)/1000:6.0f}k absorbed {100*ab/t:3.0f}% landed {100*a/t:3.0f}%  biggest landed {max(x[2]['damage'] for x in v)/1000:.0f}k"
              + ("" if tank else f"  first hits at {sorted({round(x[0]) for x in v})[:14]}"))
