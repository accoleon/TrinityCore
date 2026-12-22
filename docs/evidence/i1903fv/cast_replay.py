"""cast_replay.py: ../i1903fi/replay.py's 939 recorded +24 gathers through the rule before this branch and this branch's, all and those with Tenders; and the replay of the projected deaths."""
import collections, castlib as C, importlib.util, sys
from castlib import P
import replay as R      # ../i1903fi/replay.py
C.setup(24); Q = {}
for name, ver in (("before", "new"), ("casts counted, health order", "health"), ("this branch", "cast")):
    for h in (204, 245, 290):
        T = collections.defaultdict(lambda: [0, 0]); gone = []
        for i, (f, (tg, body, draw, d1, a, lust)) in enumerate(R.CASES):
            r = P.project(ver, tg, body("new"), draw, d1, a, lust, 1.0, .67, h * 1e3); ok = r[0] is not None and r[1] is None; Q[ver, h, i] = ok
            n = sum(e == C.TENDER for _, e, _ in tg)
            for g in ("all", "8+" if len(tg) >= 8 else "-", f"{min(n, 2)}{'+' if n >= 2 else ''} Tenders"): T[g, R.cls(f)][0] += ok; T[g, R.cls(f)][1] += 1
        print(f"{name:28s}{h}k  " + " | ".join(f"{g}: " + ", ".join("%s %d/%d" % (c, *T[g, c]) for c in ("clean", "1-2 deaths", "lost")) for g in ("all", "8+", "0 Tenders", "1 Tenders", "2+ Tenders")))
print("changed at 245k:", collections.Counter((Q["new", 245, i], Q["cast", 245, i], R.cls(f), sum(e == C.TENDER for _, e, _ in x[0])) for i, (f, x) in enumerate(R.CASES) if Q["new", 245, i] != Q["cast", 245, i]))
print("(before, now, outcome, Tenders)")
