"""heal_cap.py: whether the recorded first deaths ask for another healing limit than `party_heal`: the likelihood of the others' and the tank's first deaths and the Brier score with the limit scaled, and how many gathers it touches at all (chance moves by more than .01)."""
import facts as X, math
R = X.R; A = {k: [f for f in R.load(*s) if R.judged(f)] for k, s in (('nb+mj', ('nb', 'mj')), ('no', ('no',)))}; R.health(sum(A.values(), [])); L = X.lib('tree')
for k, F in A.items():
    base = None
    for m in (.7, .85, 1, 1.2, 1.5, 3):
        P = [X.project(L, f, party_heal=f['d']['party_heal'] * m) for f in F]; x = [min(p[0], .9999) for p in P]; y = [bool(R.event(f)) and R.event(f)[2] for f in F]
        if m == 1: base = x
        ll = sum(math.log(max(1e-4, a)) if b else math.log(1 - a) for a, b in zip(x, y)); one = [X.project(L, f)[0] for f in F]; t = [i for i in range(len(F)) if abs(x[i] - one[i]) > .01]
        print(f'{k} | limit x {m} | ll {ll:.2f} | Brier {sum((a - b) ** 2 for a, b in zip(x, y)) / len(F):.4f} | expected {sum(x):.1f} of {sum(y)} | touched {len(t)}: expected {sum(x[i] for i in t):.1f} (as is {sum(one[i] for i in t):.1f}), seen {sum(y[i] for i in t)}')
