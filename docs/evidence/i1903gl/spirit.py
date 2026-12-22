"""spirit.py: what separates the windows that end below 20% health from the others, and how long the Spirit of Hunger lives and feasts in a gather."""
from survive import *
for lab, rs in {"logs": [ref(s) for s in REFS], "ours +24": [ours(n) for n in P24], "ours +20": [ours(n) for n in P20]}.items():
    W = [(r, *w) for r in rs for w in windows(r)]
    for nm, S in (("below 20%", [w for w in W if w[10] < .2]), ("others", [w for w in W if w[10] >= .2])):
        if S: 
            hc = collections.Counter(); [hc.update(NAME[x[2]] for x in w[3]) for w in S]
            print(f"{lab:9s} {nm:10s} {len(S):3d}: raw/max {q([w[5] for w in S])} reduced to {q([w[6] / w[5] for w in S])} lost all causes {q([w[8] for w in S])} start {q([w[9] for w in S])} creatures {q([len(alive(w[0], w[2])) for w in S])} a defensive {sum(bool(pressed(w[0], w[1], w[2])) for w in S)}", {k: round(v / len(S), 2) for k, v in hc.items()}, {k: v for k, v in collections.Counter(w[0].role[w[1]].split("-")[-1] for w in S).items()} if len(rs) < 8 else "")
    life, order, two, sec4, feast = [], [], 0, 0, 0
    for r in rs:
        for m, (a, b, e) in r.mobs.items():
            if e == 245855 and b - a > 5:
                life.append(b - a); g = [v for k, v in r.mobs.items() if k != m and v[1] > a + 3 and v[0] < b]; order.append(sum(v[1] > b for v in g) / max(1, len(g)))
        F = sorted((h[0], h[3]) for h in r.hits if h[2] == FEAST); S4 = [t for t in range(int(r.hoard)) if len(alive(r, t)) >= 4]; sec4 += len(S4)
        for t in S4:
            c = {m for x, m in F if t - .6 <= x < t + .6}; feast += bool(c); two += len(c) > 1
    print(f"{lab:9s} Spirit alive s {q(life)}, share of the creatures it met that outlive it {q(order)}; of the {sec4} s with 4+ creatures under a Feast {100 * feast / sec4:.0f}%, under two {100 * two / sec4:.1f}%")
