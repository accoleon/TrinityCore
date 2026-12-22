"""The enemy forces of the stored references (docs/reference/mplus/den-of-nalorakk/*.json) at each boss's pull and at the end, and the creatures
fought before each boss by entry, beside how many of them stand there. usage: python3 refs.py DIR"""
import collections, glob, json, pathlib, statistics as st, sys
from datetime import datetime as T
HERE = pathlib.Path(__file__).resolve().parent; P = lambda s: T.fromisoformat(s.replace('Z', '+00:00')).timestamp(); rows = []; ALL = collections.defaultdict(collections.Counter)
FC = {}
for f in glob.glob(sys.argv[1] + '/*.json'):
    d = json.load(open(f)); en = d.get('enemies') or []; pulls = [p for p in d.get('pulls') or [] if p.get('is_success')]
    if not en or len(pulls) < 3: continue
    at = [P(p['pull_started_at']) for p in pulls]; got = [(P(e['finished_at']), e['enemy_forces_value'], e['npc_id']) for e in en]; end = max(t for t, _, _ in got)
    for t, v, i in got: FC[i] = v; ALL[(d['mythic_level'], d['run_id'])][(sum(t >= a for a in at), i)] += 1
    start = P(d['clock']['run_start_utc']) if d.get('clock') else P(d['completed_at']) - d['clear_time_ms'] / 1000
    full = min((t for t, _, _ in sorted(got) if sum(v for u, v, _ in got if u <= t) >= d['total_enemy_forces']), default=None); nal = P(pulls[2]['pull_ended_at'])
    rows.append((d['mythic_level'], d['run_id'], *[sum(v for t, v, _ in got if t < a) for a in at], sum(v for _, v, _ in got), full and full - start, full and nal - full))
print('| level | run | forces when The Hoardmonger is pulled | Sentinel of Winter | Nalorakk | at the end | need reached, s | before Nalorakk dies, s |\n|' + '---|' * 8)
for r in sorted(rows): print('| +{} | {} | {} | {} | {} | {} | {} | {} |'.format(*r[:6], *('-' if x is None else round(x) for x in r[6:])))
print('| median | {} runs | {} | {} | {} | {} | {} | {} |'.format(len(rows), *(round(st.median(r[i] for r in rows if r[i] is not None)) for i in range(2, 8))))
SP = [l.split('\t') for l in open(HERE / 'spawns.tsv').read().splitlines()[1:]]; sec = lambda s: 2 if float(s[4]) > -4950 else 0 if float(s[4]) > -5280 else 1
there = collections.Counter((sec(s), int(s[1])) for s in SP); names = {int(s[1]): s[2] for s in SP}; high = [k for k in ALL if k[0] >= 20]
print(f'\nCreatures of forces fought, median (least-most) of the {len(high)} runs from +20 on, by where such a creature stands\n\n| creature | forces | standing in the dream | in the snow | in the Heart of Rage | fought in all | left standing, median |\n|' + '---|' * 7)
for i, n in names.items():
    v = [sum(c for (s, e), c in ALL[k].items() if e == i) for k in high]
    if i == 244889 or not FC.get(i): continue
    t = [there[(s, i)] for s in (0, 1, 2)]; print(f'| {n} | {FC[i]} | {t[0]} | {t[1]} | {t[2]} | {st.median(v):.0f} ({min(v)}-{max(v)}) | {sum(t) - st.median(v):.0f} |')
