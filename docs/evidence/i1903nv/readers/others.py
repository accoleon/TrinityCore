"""others.py: the loss of the members beside the tank: rows against recorded, how uneven it falls on them within 5 s, and what heals it."""
import replay as R, math, collections as C
G = C.defaultdict(lambda: [0.0] * 9)
for f in R.load('no', 'nb', 'mj'):
    n = int(R.until(f)); T = R.targets(f); raw = [0.0] * (n + 1); sq = [0.0] * (n + 1); sp = [0.0] * (n + 1)
    life = {i: l for i, l in enumerate(f['life'].values())}; k = R.mult(f['level']) / R.mult(24)
    for l in f['life'].values():
        s = R.SEED.get(l[2])
        if not s or not s[1]: continue
        for i in range(max(0, int(l[0])), min(n, int(l[1]) + 1)): raw[i] += s[1] * k; sq[i] += (s[1] * k) ** 2; sp[i] += s[1] / 4 * max(s[2] / 5, s[1] / 4) * k * k
    O = [v for m, v in f['by'].items() if m[0] != 't']; g = G[f['spec'][:5], f['level'], R.band(R.size(f))]
    for i in range(4, n, 5):
        lost = [sum(v[0][i - 4:i + 1]) / 5 for v in O]; heal = [sum(v[1][i - 4:i + 1]) / 5 for v in O]; m = sum(lost) / 4
        g[0] += 1; g[1] += sum(raw[i - 4:i + 1]) / 5 / 4; g[2] += m; g[3] += sum(heal) / 4; g[4] += sum((x - m) ** 2 for x in lost) / 4; g[5] += sum(sq[i - 4:i + 1]) / 5 / 16; g[6] += sum(sp[i - 4:i + 1]) / 5
        g[7] += sum((x - y - (m - sum(heal) / 4)) ** 2 for x, y in zip(lost, heal)) / 4; g[8] += sum(max(0, x - y) ** 2 for x, y in zip(lost, heal)) / 4
print('per member, k a second | windows | rows, lost, healed | spread between members within 5 s of the loss, less the healing | from the rows: sqrt of the squares x 1.22 x .65, from the spikes x .65 | beyond')
for k, a in sorted(G.items()): q = lambda i: math.sqrt(a[i] / a[0]) / 1e3; print(*k, '|', a[0], '| %.0f %.0f %.0f | %.0f %.0f | %.0f %.0f | %.0f' % (a[1] / a[0] / 1e3, a[2] / a[0] / 1e3, a[3] / a[0] / 1e3, q(4), q(7), q(5) * 1.22 * .65, q(6) * .65, q(8)))
