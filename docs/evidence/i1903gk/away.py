#!/usr/bin/env python3
"""away.py: each stand's first death: who carried an errand (gate or boon orders), how far the tank, the healer and the nearest member stood, and the creatures that struck the member: seconds since each was first in the fight, whether the tank had hit it."""
import lib, causes, math, bisect, collections
for s in lib.PARTIES:
    P = lib.Party(s); tr = collections.defaultdict(list); own = collections.defaultdict(list); th = {}; er = collections.defaultdict(list)
    for a, g, k, x, y, q in P.ev:
        if g and x is not None: tr[g].append((a, x, y))
        if g in P.role and P.role[g] == "Tank" and k == "damage/done" and q["amount"]: th.setdefault(q["target_guid"], a)
        if k in ("gate/errand", "boon/use", "gate/use", "gate/errand_end", "boon/errand") or k == "owner/claim" and str(q.get("owner")) in ("boon", "gate"): er[g].append((a, k, q.get("result") or q.get("owner") or ""))
        if k == "controller/order" and q.get("kind") in ("boon", "gate", "offering", "use") and q.get("state") in ("fired", "accepted", "done", "issued"): er[{n: g2 for g2, n in ((z, z) for z in P.role)}.get(g, g)].append((a, "order " + q["kind"], q["state"]))
    def at(g, t):
        v = tr[g]; i = bisect.bisect_right(v, t, key=lambda z: z[0]) - 1; return v[i][1:] if i >= 0 else None
    for t, g, p, x, y in causes.stands(P):
        d = {P.role[o]: math.dist(at(o, t), (x, y)) for o in P.role if o != g}
        src = collections.Counter(q["source_guid"] for a, q, *_ in P.taken[g] if t - 6 <= a <= t + .05 and q["source_guid"].startswith("Crea"))
        M = [(P.mob[m][4].split()[-1], round(t - P.mob[m][0], 1), "tank hit" if th.get(m, 9e9) < t else "tank not") for m in src if m in P.mob]
        c = collections.Counter((n, w) for n, _, w in M); e = [z for z in er[g] if t - 45 <= z[0] <= t]
        print(f"{s} {t:6.1f} {P.role[g]:6s} yd to: " + " ".join(f"{k} {v:.0f}" for k, v in d.items()) + " | struck by " + ", ".join(f"{v} {n} ({w})" for (n, w), v in c.items()) + f" | newest {min([a for _, a, _ in M] or [0])}s oldest {max([a for _, a, _ in M] or [0])}s | errands: " + ("; ".join(f"{a-t:.0f} {k} {r}" for a, k, r in e[-4:]) or "-"))
