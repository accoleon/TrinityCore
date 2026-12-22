"""mana.py: the healer's mana before The Hoardmonger's pull: its net change a second in a fight by the creatures fighting, between fights, and its lowest value."""
import collections, statistics as st, state as S
MAX = 283920
for lvl in (20, 24):
    A = collections.defaultdict(list); low = []; dr = []
    for n, q in S.parties().items():
        if q.p["level"] != lvl: continue
        m = [(s, x) for s, x, _ in q.p["mana"] if s < q.end]; dead = [(a, b) for a, b, g in q.dead if g == q.p["healer"]]; low.append((min(x for s, x in m), n))
        for (a, x), (b, y) in zip(m, m[1:]):
            if b - a < .2 or b - a > 15 or any(a <= z <= b or a <= w <= b for z, w in dead): continue
            c = len(q.fighting((a + b) / 2, False)); A["0" if not c else "1-2" if c < 3 else "3-7" if c < 8 else "8+"].append((b - a, (y - x) * 100))
    print(f"+{lvl} lowest", [(round(x, 2), n) for x, n in sorted(low)])
    for k, v in sorted(A.items()): print(f"  {k} creatures: {sum(d for d, _ in v):.0f} s, mana {sum(x for _, x in v) / sum(d for d, _ in v):+.2f}% a second")
