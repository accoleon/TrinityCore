"""slashes.py DB RUN: when Spectral Slash 1255577 hits, by 5 s of the 65 s cycle and role, the member's movement owner and its yards moved in the second before, and how many hits came within 3 s of a
former one on the same member."""
import sys, os, json, collections as C
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from ours import load, role
B = C.Counter(); R = C.Counter(); W = C.Counter(); rep = n = 0
for p in load(sys.argv[1], int(sys.argv[2]), "Nalorakk"):
    end = min([p["len"]] + [d[1] for d in p["deaths"]]); own = {}; last = {}
    for t, g, k, ty, x, y, d in p["ev"]:
        if k == "Movement.owner": own[g] = d.get("owner") if ty == "claim" else None
        if k == "Combat.damage" and ty == "taken" and d.get("spell") == 1255577 and 0 <= t <= end:
            n += 1; B[int(t % 65 // 5) * 5] += 1; R[role(p, g)] += 1; W[role(p, g), own.get(g)] += 1
            rep += t - last.get(g, -9) < 3; last[g] = t
print("hits", n, "within 3 s of the last on the same member", rep); print("by cycle second", dict(sorted(B.items()))); print("by member", dict(R)); print("movement owner", W.most_common(14))
