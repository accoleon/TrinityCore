"""load.py: why the members beside the tank lose less in heavy gathers than the projection expects: second by second, the rows' damage on them (reach taken in) against what they lost, and the mean square of the loss beyond healing against the projection's of the same second (without the seconds beside The Winter Squall; `all`: with them)."""
import facts as X, math, sys, collections as C
R = X.R; F = [f for f in R.load('no', 'nb', 'mj') if R.judged(f)]; R.health(F)
def bs(m, d):
    if d <= 0: return m * m if m > 0 else 0
    z = m / d; return (m * m + d * d) * .5 * math.erfc(-z / 2 ** .5) + m * d * math.exp(-.5 * z * z) / math.sqrt(2 * math.pi)
S = C.defaultdict(lambda: [0] * 7); E = C.defaultdict(lambda: [0, 0.0, 0.0])
for f in F:
    d = f['d']; k = R.mult(f['level']) / R.mult(24); L = [l for l in f['life'].values() if l[2] in R.SEED]; O = [(m, v) for m, v in f['by'].items() if m[0] != 't']; n = int(R.until(f))
    for i in range(4, n):
        row = [(R.SEED[l[2]][1] * k, .35 if l[2] == R.SQUALL else 1) for l in L if l[0] <= i - 2 < l[1]]; raw = sum(a for a, _ in row); sq = math.sqrt(sum((a * b) ** 2 for a, b in row)); r = d['other_reach'] / 4
        if not raw or ('all' not in sys.argv and any(l[2] == R.SQUALL and l[0] <= i < l[1] for l in L)): continue
        q = sum(v[2] or 1e6 for m, v in O) / len(O); per = raw * r / q
        lost = sum(sum(v[0][i - 4:i + 1]) for m, v in O) / 5 / 4; own = sum(sum(v[1][i - 4:i + 1]) for m, v in O) / 5 / 4
        sqs = sum(max(0, (sum(v[0][i - 4:i + 1]) - sum(v[1][i - 4:i + 1])) / 5) ** 2 / (v[2] or 1e6) ** 2 for m, v in O) / 4
        b = f['level'], min(int(per / .01), 12); s = S[b]; s[0] += 1; s[1] += per; s[2] += lost / q; s[3] += own / q; s[4] += sqs; s[5] += .5 * (d['other_spread'] * sq * r / q) ** 2; s[6] += len(row)
for b, s in sorted(S.items()): print(f'+{b[0]} rows times reach {b[1]}-{b[1] + 1} % of health a second | {s[0]:5} s, {s[6] / s[0]:.1f} casting creatures | lost {s[2] / s[0]:.2%} against {s[1] / s[0]:.2%}: {s[2] / s[1]:.2f} | healed {s[3] / s[0]:.2%} | square beyond healing, seen over projected {s[4] / s[5]:.2f}')
E2 = C.defaultdict(list)
