"""overlap.py: for every second the overlap could be asked: which conditions were false, and what the next route pull's question would have answered (beside.py)."""
import collections, sys, beside as B, state as S
MANA = "healer's mana under 95%"
for lvl in (20, 24):
    A = {k: collections.Counter() for k in ("nothing false", "only mana", "only forced", "only other")}; ex = collections.defaultdict(list)
    for n, q in B.PARTIES.items():
        if q.p["level"] != lvl: continue
        for t in range(int(q.end)):
            F, r = q.state(t)
            if not F or any(k in r for k in ("recovery", "no pack (cleared)", "gather or walk", "walked on already")) or len(r) > 1: continue
            k = "nothing false" if not r else "only mana" if MANA in r else "only forced" if "forced fight" in r else "only other"
            a, d = B.ask(q, t, as_read=True); b, e = B.ask(q, t)
            A[k][a, b] += 1; ex[k, a, b].append((n, t, d, e))
    print(f"\n+{lvl}")
    for k, c in A.items():
        print(k, sum(c.values()))
        for (a, b), v in c.most_common(): print(f"   {v:5d} s  as read: {a} | one creature's spike: {b} | e.g. {ex[k, a, b][len(ex[k, a, b]) // 2]}")
