"""rule_fit.py: which pick rule gives the logged victims of Rotten Supplies. The logged cast times and casters of the eight stored runs are replayed 400 times with each rule; printed: the figures of the
logs, then of each rule. A rule is weight = own (the caster's previous victim) x in (hit by another Gatherer less than 1.5 s ago) x mid (1.5-15 s ago)."""
import random
from common import *
R = []
for s in REFS:
    r = ref(s); non = [g for g in r.role if g != r.tank]; R.append((non, sorted((h[0], h[3], h[1]) for h in r.hits if h[2] == RS and h[1] != r.tank)))
def play(non, H, own, inn, mid, rnd):
    prev, hist, out = {}, [], []
    for t, m, _ in H:
        w = []
        for g in non:
            d = min([t - a for a, n, v in hist if v == g and n != m], default=99); w.append((own if prev.get(m) == g else 1) * (inn if d < 1.5 else mid if d < 15 else 1))
        v = rnd.choices(non, w)[0]; prev[m] = v; hist.append((t, m, v)); out.append((t, m, v))
    return out
def stats(L):
    c = collections.Counter(); same = [0, 0]; three = collections.Counter(); worst = []
    for H in L:
        prev = {}; rounds = []
        for i, a in enumerate(H):
            if a[1] in prev: same[0] += prev[a[1]] == a[2]; same[1] += 1
            prev[a[1]] = a[2]
            if rounds and a[0] - rounds[-1][-1][0] < 1.5: rounds[-1].append(a)
            else: rounds.append([a])
            for b in H[i + 1:]:
                d = b[0] - a[0]
                if d >= 15: break
                if b[1] != a[1]: k = "<0.2" if d < .2 else "<1.5" if d < 1.5 else "<5" if d < 5 else "<10" if d < 10 else "<15"; c[k, b[2] == a[2]] += 1
        for x in rounds:
            if len(x) == 3: three[len({h[2] for h in x})] += 1
            if len(x) > 1: worst.append(max(collections.Counter(h[2] for h in x).values()) >= 2)
    return [100 * c[k, True] / max(1, c[k, True] + c[k, False]) for k in ("<0.2", "<1.5", "<5", "<10", "<15")] + [100 * same[0] / same[1], 100 * three[3] / max(1, sum(three.values())), 100 * three[1] / max(1, sum(three.values())), 100 * sum(worst) / len(worst)]
print("percent: two Gatherers on one member <0.2 s, <1.5, <5, <10, <15 | the caster's previous victim again | rounds of three: all different, all one | rounds of 2+ with a member hit twice")
obs = stats([H for _, H in R]); print(f"{'logs':28s}", " ".join(f"{x:5.0f}" for x in obs))
for own, inn, mid in ((1, 1, 1), (2, 1, 1), (2, .13, .13), (2, .5, .13), (2, .5, .25), (2, .5, .5), (2, .3, .3), (3, .5, .3), (3, .5, .5), (3, .3, .3)):
    S = [stats([play(n, H, own, inn, mid, random.Random(i * 7 + j)) for j, (n, H) in enumerate(R)]) for i in range(150)]; m = [st.mean(x) for x in zip(*S)]; sd = [st.pstdev(x) for x in zip(*S)]
    print(f"own {own} in {inn} mid {mid}".ljust(28), " ".join(f"{x:5.0f}" for x in m), "  chi2 %.1f" % sum(((o - a) / max(b, 1)) ** 2 for o, a, b in zip(obs, m, sd)))
