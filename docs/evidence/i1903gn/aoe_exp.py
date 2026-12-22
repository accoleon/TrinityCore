"""A dealer's damage a second by the enemies the dealer itself hits in five seconds, and the exponent of a least-squares line through
the logarithms, fitted on every second party and judged on the others. Windows where it hits nothing are left out. aoe_exp.py ours.pkl"""
import pickle, sys, math, collections as C, statistics as st
K = sorted(pickle.load(open(sys.argv[1], 'rb')).values(), key=lambda k: (k['level'], k['name'])); W = 5
def windows(keys):
    out = C.defaultdict(list)
    for k in keys:
        dmg = C.Counter(); hit = C.defaultdict(set)
        for t, g, d in k['rows']['damage.done']:
            s = k['members'].get(g)
            if s in ('Arms', 'Feral', 'Outlaw') and d['target_entry']:
                dmg[s, int(t // W)] += d['amount']; hit[s, int(t // W)].add(d['target_guid'])
        for (s, w), a in dmg.items(): out[s].append((len(hit[s, w]), a / W, k['level']))
    return out
def fit(rows):
    x = [math.log(n) for n, a, l in rows]; y = [math.log(max(a, 1)) for n, a, l in rows]; mx, my = st.mean(x), st.mean(y)
    b = sum((p - mx) * (q - my) for p, q in zip(x, y)) / sum((p - mx) ** 2 for p in x); return b, my - b * mx
A, B = windows(K[::2]), windows(K[1::2])
for s in ('Arms', 'Feral', 'Outlaw'):
    for name, r in (('tuning', A[s]), ('judging', B[s])):
        med = {n: st.median([a for m, a, l in r if m == n]) for n in range(1, 21) if sum(m == n for m, a, l in r) >= 8}
        one = med.get(1, 1)
        print('%-7s %-8s n %5d exponent %.2f  median k/s by enemies: %s' % (s, name, len(r), fit(r)[0], ' '.join('%d:%.0f' % (n, v / 1e3) for n, v in med.items())))
print('all     tuning exponent %.2f, judging %.2f' % (fit(sum(A.values(), []))[0], fit(sum(B.values(), []))[0]))
