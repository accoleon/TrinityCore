#!/usr/bin/env python3
"""wavetable.py PARTY.json LEVEL | --log LOG.json: one line a trash wave (first hits less than 8 s apart): the creatures of earlier waves alive at its first hit and the share of
their health left (from the recorded hits; the log's by the time between first and last hit), the creatures drawn. Ours also: when the puller left (the row that let it:
`overlap`, `walk_on`, or `pull` after the last kill), the seconds from there to the first hit, the last rule that refused before it, and the seconds each rule stood."""
import sys, json, collections as C
from causes import trash_of, waves, states, DEN


def left(prev, t): return sum(max(0.0, 1 - (sum(a for s, a in v[4] if s <= t) if len(v) > 4 else (t - v[1]) / max(1.0, v[2] - v[1]) * v[3]) / v[3]) for v in prev) / len(prev) if prev else 0.0


if sys.argv[1] == '--log':
    l = json.load(open(sys.argv[2]))[0]; B = [(236, 500), (984.6, 1040), (1587, 1830)]
    life = [('x', a, b, d) for a, b, d in l['life'] if d > 200000 and not any(x <= a <= y for x, y in B)]; w = waves(life)
    print('wave_s drawn alive_before health_left')
    for i, x in enumerate(w):
        prev = [v for v in life if v[1] < x['t'] <= v[2]]; print(f"{x['t']:6.0f} {len(x['m']):5d} {len(prev):5d} {left(prev, x['t']):5.2f}")
    sys.exit()
print('party wave_s drawn alive_before health_left left_by lead_s last_refusal seconds_by_rule after_death')
for p in json.load(open(sys.argv[1])):
    if p['level'] != int(sys.argv[2]): continue
    T = trash_of(p); w = waves(T); st = states(p['rows'], p['end']); last = 0.0
    for x in w:
        t = x['t']; prev = [v for v in T if v[1] < t <= v[2]]
        go = [(a, r[2]['result']) for r in p['rows'] for a in [r[0]] if last < a <= t and ((r[1] == 'leftover' and r[2]['result'] in ('overlap', 'walk_on')) or (r[1] == 'pull' and r[2]['result'] == 'pulling'))]
        why = C.Counter(); u = last
        for (a, s), (b, _) in zip(st, st[1:] + [(1e9, '')]):
            if max(a, last) < min(b, t): why[s] += min(b, t) - max(a, last)
        g = go[-1] if go else (t, '-'); g = next((y for y in go if y[1] == 'overlap' and t - y[0] < 20), g)
        ref = [s for a, s in st if last < a < g[0] and not s.startswith(('walks', 'joined', 'gather', 'pull ', 'no pack', 'no ref'))]
        print(p['run'], f"{t:6.0f} {len(x['m']):3d} {len(prev):3d} {left(prev, t):5.2f} {g[1]:8} {t - g[0]:5.1f} [{ref[-1] if ref else ''}]", '; '.join(f'{k} {v:.0f}' for k, v in why.most_common(4)), 'after a death' if any(last <= d <= t for d, _ in p['dead']) else ''); last = t
