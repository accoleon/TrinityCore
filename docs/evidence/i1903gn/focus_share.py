"""A dealer's single-target damage over its whole damage by the creatures the party hits, from the stands. focus_share.py stands.pkl ours.pkl"""
import pickle, sys, collections as C, statistics as st
S = pickle.load(open(sys.argv[1], 'rb')); K = {k['name']: k for k in pickle.load(open(sys.argv[2], 'rb')).values()}
A = C.defaultdict(lambda: [0, 0]); M = C.defaultdict(list)
for s in S:
    k = K[s['party']]; tot = C.Counter(); hit = C.defaultdict(set)
    for t, g, d in k['rows']['damage.done']:
        x = int(t - s['start']) if t >= s['start'] else -1
        if 0 <= x < s['n'] and d['target_entry']: tot[k['members'].get(g), x] += d['amount']; hit[x].add(d['target_guid'])
    for d in ('Arms', 'Feral', 'Outlaw'):
        for x in range(s['n']):
            f = sum(c['by'].get(d, [0] * s['n'])[x] for c in s['creatures'].values()); n = min(len(hit[x]), 14)
            A[d, n][0] += f; A[d, n][1] += tot[d, x]; M[d, n].append(f)
for d in ('Arms', 'Feral', 'Outlaw'): print(d, '  '.join('%d: %.0f%% %.0fk' % (n, 100 * A[d, n][0] / max(1, A[d, n][1]), st.mean(M[d, n]) / 1e3) for n in range(1, 15) if (d, n) in A))
for n in range(1, 15): 
    a = sum(A[d, n][0] for d in ('Arms', 'Feral', 'Outlaw')); b = sum(A[d, n][1] for d in ('Arms', 'Feral', 'Outlaw')); print(n, 'share %.2f, share times creatures %.2f' % (a / max(b,1), n * a / max(b,1)), end='; ')
