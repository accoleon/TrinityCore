"""saves.py: the heavy windows of survive.py, what became of the raw damage, in shares of maximum health (means): taken off by reductions, taken by shields, regained within the window, left as lost health; by whether a
defensive was pressed, and by members within 8 yd. Then casts of the four spells per caster-minute with and without a stop or crowd control on that creature kind (from values.txt: equal, so stops take none away)."""
from survive import *
def row(S):
    m = lambda f: st.mean(f(w) for w in S); end = lambda w: w[4][-1][8] / w[4][-1][9]
    return f"n {len(S):3d} raw {m(lambda w: w[5]):.2f} = reductions {m(lambda w: w[5] - w[6]):.2f} + shields {m(lambda w: w[7]):.2f} + lost {m(lambda w: w[6] - w[7]):.2f} (other hits {m(lambda w: w[8] - w[6] + w[7]):.2f}); regained {m(lambda w: w[8] - (w[9] - end(w))):.2f}, start {m(lambda w: w[9]):.2f}, lowest {m(lambda w: w[10]):.2f}"
for lab, rs in {"logs +23..+25": [ref(s) for s in REFS[5:]], "ours +24": [ours(n) for n in P24]}.items():
    W = [(r, *w) for r in rs for w in windows(r)]; big = [w for w in W if len(alive(w[0], w[2])) >= 7]
    print(lab); print("  all, 7+ creatures   ", row(big))
    for nm, f in (("a defensive pressed", lambda w: bool(pressed(w[0], w[1], w[2]))), ("none pressed", lambda w: not pressed(w[0], w[1], w[2])), ("2+ members in 8 yd", lambda w: near(w[0], w[1], w[2]) >= 2), ("0-1 members in 8 yd", lambda w: near(w[0], w[1], w[2]) < 2)):
        S = [w for w in big if f(w)]; print(f"  {nm:20s}", row(S) if S else "-")
