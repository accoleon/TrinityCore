"""bigstands.py: our stands of 8+ creatures one by one: when each dealer's major went before and after the stand, and what the fight before it was at that cast."""
from latency import *
for q in G["ours"]:
    if max(q.n[k] for k in range(15)) < 8: continue
    print(f"{q.label:28s} S {q.S:5.0f} s begin {q.begin:5.1f} alive -10/0/5/10/20 {[q.alive(k) for k in (-10, 0, 5, 10, 20)]}", end="")
    for sp in DPS:
        t = [x for x, a in q.allcasts[sp] if a in M1[sp]]; b = [x for x in t if x < -3]; f = [x for x in t if x >= -3]
        print(f" | {sp.split('-')[1]} before {b[-1] if b else float('nan'):6.1f} after {f[0] if f else float('nan'):5.1f} dead {q.dead[sp] if q.dead[sp] < 900 else '-'}", end="")
    print()
