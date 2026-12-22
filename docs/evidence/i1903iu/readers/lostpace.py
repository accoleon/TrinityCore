"""lostpace.py SET...: in the Avatar fights that ended in its death, the party's damage a second in the windows after a Glacial Tomb volley lands and
after Pulverize begins, over its damage in the seconds outside both (0 to 8 s); tomb damage apart."""
import statistics as S
from afights import *
W = collections.defaultdict(list)
for s in sys.argv[1:]:
    for f in fights(s):
        if not f['end']: continue
        b = collections.Counter(); tb = collections.Counter()
        for r in f['done']: (tb if r[3] == TOMBN else b)[int(r[0])] += r[4]
        V = [v['land'] for v in f['vol']]; P = [t for t, sp, *_ in f['ecasts'] if sp == PULV]
        out = [b[k] for k in range(5, int(f['end']) - 5) if not any(v - 1 <= k < v + 8 for v in V) and not any(p - 1 <= k < p + 8 for p in P)]
        if len(out) < 5: continue
        base = S.mean(out)
        for lab, X in (('tomb', V), ('pulverize', P)):
            for t in X:
                if 5 < t < f['end'] - 14:
                    for k in range(8): W[lab, k].append((b[int(t) + k] / base, tb[int(t) + k] / base))
for lab in ('tomb', 'pulverize'):
    print(lab, 'n', len(W[lab, 0]), 'others', [round(S.mean(x[0] for x in W[lab, k]), 2) for k in range(8)], 'tombs', [round(S.mean(x[1] for x in W[lab, k]), 2) for k in range(8)])
