"""Seconds between the fights round the bosses, from the last hit on one part to the first on the next: references and our +2 parties.

usage: uv run --no-project --with 'click>=8.5,<9' python3 waits.py REF_ID... [-- DB:RUN ...]   (DB:RUN:LEVEL for another keystone level than 2)"""
import statistics as st, sys
import after_clock as A
a = sys.argv[1:]; k = a.index('--') if '--' in a else len(a); m = A.mpc(); rows = {'reference': [], 'ours +2': []}
src = [('reference', A.ref(x, m)) for x in a[:k]] + [('ours +2', x) for p in a[k + 1:] for x in A.ours(p.split(':')[0], int(p.split(':')[1]), int((p.split(':') + [2])[2]))]
for who, (name, h) in src:
    last = lambda s, lo, hi: max((t for t, e, _, d in h if e in s and d and lo < t < hi), default=None)
    b = A.cut(h); g = lambda x, y: None if x is None or y is None else y - x
    r = [g(b[0], b[1] and min(t for t, e, _, d in h if e in A.VALLEY and d and t > b[0] + 1)), b[2] and g(last(A.WINTER, b[1], b[2]), b[2]), b[3] and g(b[3], next((t for t, e, _, d in h if e in A.HEART and t > b[3]), None)),
         b[4] and g(last(A.HEART, b[3], b[4]), b[4]), b[5] and g(last({A.NANEA}, b[4], b[5]), b[5]), b[4] and g(b[4], last({A.NANEA}, b[4], b[5] or 9e9))]
    rows[who].append(r); print(who, name, [None if x is None else round(x) for x in r])
for who, R in rows.items():
    if R: print(who, 'median:', '; '.join(f"{n} {st.median(v):.0f}" for n, v in zip(['boss to route pull 16', 'last of Winter to Sentinel', 'Sentinel to route pull 23', 'last pack to Nanea', 'Nanea to Nalorakk', 'Nanea fought'], ([x for x in c if x is not None] for c in zip(*R))) if v))
