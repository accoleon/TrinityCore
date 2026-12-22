"""Cast timers of every creature: first cast after the engage and the time between two starts, apart by how the earlier one ended. Retail beside ours.
Usage: casts.py RETAIL.json OURS.json [--detail ENTRY]   ours pooled over both key levels (timers do not depend on the level)
`after interrupt` = an interrupt logged within the cast; `stopped` = neither a finish nor an interrupt (stun, displacement, sight, death excluded: the unit has to start another cast)."""
import collections as C, json, sys
from casts_lib import INST, NAME, SP, life, q, show
R, O = (json.load(open(f)) for f in sys.argv[1:3])
def collect(D):
    first, gap, dur, n, back, anyg = (C.defaultdict(list) for _ in range(6)); res = C.Counter()
    for x in D['units']:
        if x['entry'] not in NAME: continue
        S = life(x); ev = C.defaultdict(list)
        begins = [c for c in x['casts'] if c[2] == 'begin']; fins = [c for c in x['casts'] if c[2] == 'cast']; bs = {c[1] for c in begins}
        L = []
        for b in begins:
            f = next((c[0] for c in fins if c[1] == b[1] and 0 <= c[0] - b[0] < 12), None)
            nb = next((c[0] for c in begins if c[0] > b[0] + .05), 1e9)
            if f is not None and f > nb: f = None
            i = next((k[0] for k in x['ints'] if (k[2] == b[1] or not k[2]) and 0 <= k[0] - b[0] < 8 and k[0] <= nb), None)
            how = 'cut' if i is not None and (f is None or i < f) else 'done' if f is not None else 'stop'
            L.append((b[0], b[1], how, i if how == 'cut' else f)); res[x['entry'], b[1], how] += 1
            if how == 'done': dur[x['entry'], b[1]].append(f - b[0])
        for c in fins:
            if c[1] not in bs and c[1] in SP and c[1] not in {v[0] for v in INST.values()}: L.append((c[0], c[1], 'done', c[0])); res[x['entry'], c[1], 'done'] += 1
        for h, (s, g) in INST.items():
            t = sorted(k[0] for k in x['hits'] if k[1] == h and (h != 1238439 or 1))
            last = -1e9
            for a in t:
                if a - last > g: L.append((a, s, 'done', a)); res[x['entry'], s, 'done'] += 1
                last = a
        L.sort()
        for lo, hi in S:
            seq = [l for l in L if lo <= l[0] <= hi]; seen = {}
            for k, l in enumerate(seq):
                if l[1] not in seen: first[x['entry'], l[1]].append(l[0] - lo)
                else:
                    p = seen[l[1]]; gap[x['entry'], l[1], p[2]].append(l[0] - p[0])
                if k:
                    p = seq[k - 1]; anyg[x['entry'], p[2]].append(l[0] - p[0])
                    if p[2] == 'cut': back[x['entry'], l[1]].append(l[0] - p[3])
                seen[l[1]] = l
    return first, gap, dur, res, back, anyg
A, B = collect(R), collect(O)
def ratio(a, b): return f'{q(b,.5)/q(a,.5):.2f}' if a and b and q(a, .5) else '-'
keys = sorted({k for X in (A, B) for k in X[0]}, key=lambda k: (k[0], k[1]))
if '--detail' not in sys.argv:
    print('| creature | cast | value | retail median (p10-p90) n | ours | ours/retail |\n|---|---|---|---|---|---|')
    for k in keys:
        if k[1] not in SP: continue
        rows = [('first, s after engage', A[0][k], B[0][k])] + [(f'start to start after {w}', A[1][k + (h,)], B[1][k + (h,)]) for h, w in (('done', 'a finished one'), ('cut', 'an interrupt'), ('stop', 'a stopped one'))]
        rows += [('all starts', sum((A[1][k + (h,)] for h in ('done', 'cut', 'stop')), []), sum((B[1][k + (h,)] for h in ('done', 'cut', 'stop')), [])), ('interrupt to this start', A[4][k], B[4][k]), ('cast time', A[2][k], B[2][k])]
        for w, a, b in rows:
            if a or b: print(f'| {NAME[k[0]]} | {SP[k[1]]} | {w} | {show(a)} | {show(b)} | {ratio(a, b)} |')
        o = lambda X: '/'.join(str(X[3][k + (h,)]) for h in ('done', 'cut', 'stop'))
        print(f'| {NAME[k[0]]} | {SP[k[1]]} | finished/interrupted/stopped | {o(A)} | {o(B)} | |')
    for e in sorted({k[0] for k in A[5]}):
        for h, w in (('done', 'finished'), ('cut', 'interrupted'), ('stop', 'stopped')):
            a, b = A[5][e, h], B[5][e, h]
            if len(a) > 9: print(f'| {NAME[e]} | any cast | start to next start, {w} | {show(a)} | {show(b)} | {ratio(a, b)} |')
else:
    e = int(sys.argv[sys.argv.index('--detail') + 1])
    for X, n in ((A, 'retail'), (B, 'ours')):
        for i, w in ((0, 'first'), (1, 'gap'), (4, 'back'), (5, 'any')):
            for k, v in sorted(X[i].items(), key=str):
                if k[0] == e: print(n, w, SP.get(k[1], k[1]), k[2:], len(v), sorted(C.Counter(round(a * 2) / 2 for a in v).items())[:60])
