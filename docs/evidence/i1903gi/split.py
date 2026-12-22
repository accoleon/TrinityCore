"""split.py: route pulls 1-9 and 10-12 cut into gathers fought one after the other: route order (the longest prefix that lives, again and again) against the quickest of all cuts in two or three sets that live; seconds of kills only."""
import functools, itertools, statistics as st, beside as B, later
from sets import N
import state as S
for lvl, who in ((20, "tb"), (24, "ub")):
    q = B.PARTIES[who]; med = {k: st.median(B.model(p, 300)[k] for p in B.PARTIES.values() if p.p["level"] == lvl) for k in B.model(q, 10)}
    for name, nums, m in (("1-9", range(1, 10), B.model(q, 10)), ("10-12", range(10, 13), med)):
        u = later.packs(q, 15, nums); full = (1 << len(u)) - 1; lab = lambda b: " ".join(f"{n}:" + "".join(sorted(N[S.SP[s][0]] for s in p)) for i, (n, p) in enumerate(u) if b >> i & 1)
        @functools.lru_cache(None)
        def kill(b):
            r = later.live(q, 15, [x for i, x in enumerate(u) if b >> i & 1], m=m); return r[0] if r[0] is not None and r[1] is None else None
        left = full; order = []
        while left:
            take = 0
            for i in range(len(u)):
                if left >> i & 1:
                    if take and kill(take | 1 << i) is None: break
                    take |= 1 << i
            order.append(take); left &= ~take
        @functools.lru_cache(None)
        def best(b, k):
            if not b: return 0, ()
            if not k: return 1e9, ()
            low = b & -b; r = (1e9, ()); s = b
            while s:
                if s & low and kill(s) is not None:
                    x = best(b & ~s, k - 1)
                    if kill(s) + x[0] < r[0]: r = (kill(s) + x[0], (s,) + x[1])
                s = (s - 1) & b
            return r
        t = [kill(b) for b in order]; print(f"+{lvl} route pulls {name}: in order {sum(x or 0 for x in t):.0f} s:", " || ".join(f"{lab(b)} ({x if x else 0:.0f}{'' if x else ' ends a member'})" for b, x in zip(order, t)))
        for k in (2, 3): x = best(full, k); print(f"   quickest in {k}: {x[0]:.0f} s:", " || ".join(f"{lab(b)} ({kill(b):.0f})" for b in x[1]))
