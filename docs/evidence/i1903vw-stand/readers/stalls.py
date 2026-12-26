"""stalls.py ARCHIVE: 1000 ms and more without a row of a party (samples, damage taken and done) in its play, with the wall clock; then the deaths within 6 s after one. Times are the machine's local time."""
from common import *
import collections, datetime
W = collections.defaultdict(list); dead = []
for k, v in KEYS.items():
    g = ','.join(map(str, guids(k))); T = set()
    for t in ('member_sample', 'damage_taken', 'damage_done'): T |= {x for x, in c.execute(f'select t from {t} where run_id=? and guid in ({g}) and t between ? and ?', (v[1], v[3], v[4]))}
    T = sorted(T); gaps = [(a, b - a) for a, b in zip(T, T[1:]) if b - a >= 1000]
    for a, d in gaps:
        w = next((x for x in W if abs(x - a) < 1500), a); W[w].append((v[0], sec(k, a), d))
    dead += [(v[0], sec(k, t)) for t, _, _ in rows(k, 'death', 'died') if any(a <= t <= a + d + 6000 for a, d in gaps)]
for w, p in sorted(W.items()): print(f"{datetime.datetime.fromtimestamp(w / 1000):%H:%M:%S} {max(x[2] for x in p) / 1000:.1f} s in {len(p)} parties, seconds of their keys {min(x[1] for x in p):.0f} to {max(x[1] for x in p):.0f}: {' '.join(sorted({x[0] for x in p}))}")
print('parties with one', len({x[0] for p in W.values() for x in p}), 'of', len(KEYS), '| deaths within 6 s after one', dead)
