"""trace.py ARCHIVE KEY LO HI: second by second each member's distance to the healer, health, and what moved it (`steer.leg`, `owner.claim`, `way.round`, `lead`, `pull.stand_reason`)."""
from reach import *
label, lo, hi = sys.argv[2], int(sys.argv[3]), int(sys.argv[4])
k = next(i for i, v in KEYS.items() if v[0] == label); start = KEYS[k][3]
healer, tank = guids(k, 65)[0], guids(k, 250)[0]; order = [tank, healer] + [g for g in guids(k) if g not in (healer, tank)]
S = {g: series(k, g) for g in order}; T = {g: [r[0] for r in S[g]] for g in order}
ev = collections.defaultdict(list)
for f, ty, fn in (("steer", "leg", lambda p: "leg:" + str(p.get("why") or p.get("caller") or p.get("reason") or p.get("by"))), ("owner", "claim", lambda p: "own:" + p["owner"]), ("owner", "refused", lambda p: f"ref:{p['owner']}<{p['asker']}"),
                  ("way", "round", lambda p: f"way:{p['result']}/{p.get('entry')}{'P' if p.get('patrol') else ''}@{p.get('creature_yd', 0):.0f}"), ("lead", "regroup", lambda p: f"lead:{p['result']} {p.get('straggler','')} {p.get('straggler_yd',0):.0f}"),
                  ("pull", "stand_reason", lambda p: "why:" + str(p.get("why") or p.get("reason"))), ("follow", "follow", lambda p: "fol:" + p["state"] + "/" + p["why"]), ("follow", "stop", lambda p: "folstop:" + str(p.get("why")))):
    for t, g, p in rows(k, f, ty, start + lo * 1000, start + hi * 1000): ev[g, int(sec(k, t))].append(fn(p))
for s in range(lo, hi):
    t = start + s * 1000 + 500; h = at(S[healer], T[healer], t); out = []
    for g in order:
        a = at(S[g], T[g], t)
        u = collections.Counter(ev[g, s])
        out.append(f"{SPEC[MEMBERS[g][2]][:4]} " + ("-" if not a or not a[6] & 1 else f"{a[1]:.0f},{a[2]:.0f} {'c' if a[6]&4 else '.'}{'m' if a[6]&2 else 's'} {100*a[4]/max(1,a[5]):.0f}% {math.dist(a[1:4], h[1:4]) if h else -1:.0f}yd ") + ",".join(f"{x}" + (f"x{n}" if n > 1 else "") for x, n in u.items()))
    print(s, " | ".join(out))
