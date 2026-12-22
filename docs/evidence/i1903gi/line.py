"""line.py [party...]: each stretch of fighting before The Hoardmonger's pull: from-to, the creatures by route pull (o: off the route, +spawn), deaths."""
import sys, collections, state as S
N = {241808: "Matr", 241809: "Year", 241813: "Gath", 241814: "Tend", 241816: "Strk", 245855: "SPIR", 245567: "Effi", 245752: "Lone", 244941: "244941", 245750: "245750"}
for n, q in S.parties().items():
    if len(sys.argv) > 1 and n not in sys.argv[1:]: continue
    print(f"\n{n} +{q.p['level']} boss {q.end:.0f}"); ss = [t for t in range(int(q.end)) if q.fighting(t, False)]; f = []
    for x in ss:
        if f and x - f[-1][1] <= 3: f[-1][1] = x
        else: f.append([x, x])
    for a, b in f:
        c = [c for c in q.cr.values() if c["a"] <= b and c["z"] >= a and c["entry"] not in S.SUMMONS]
        print(f"  {a}-{b} ({b-a}) n={len(c)}", " ".join(f"{x['a']:.0f}-{x['z']:.0f}:{S.OF.get(x['spawn'], 'o' + str(x['spawn'] - 11000000))}{N.get(x['entry'], x['entry'])}{'' if x['dead'] else '!'}" for x in sorted(c, key=lambda x: x["a"])), "| deaths", " ".join(f"{s:.0f}" for s, *_ in q.p["deaths"] if a <= s <= b + 3))
