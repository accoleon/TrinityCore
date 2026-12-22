"""t8.py WORKDIR: how the first Spirit of Hunger comes to the stand: the gather's rows, its first contact, its place against the stand."""
import sys
from common import *
W = sys.argv[1]; O = cached(W + "/ih8.pkl", None)
for k, P in O.items():
    print("==", k)
    for s, m, kk, d in P["other"]:
        if kk in ("pull.chain", "pull.walk_plan", "pull.stand", "pull.engaged", "pull.leftover") and s < 25:
            if kk == "pull.engaged" and d.get("entry") != SPIRIT: continue
            print(f"  {s:6.1f} {m:6} {kk} " + " ".join(f"{a}={b}" for a, b in d.items() if a not in ("group", "instance_id", "units") and b not in ("", None))[:330])
