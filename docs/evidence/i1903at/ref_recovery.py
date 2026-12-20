#!/usr/bin/env python3
"""Death-to-next-pull gaps in the stored Den of Nalorakk Mythic+ references.

For each raider.io death (approximate_died_at, ms from the run start), the next pull is the earliest later
enemy start (the run's `enemies[].started_at`, the first engagement of each enemy type, and the boss pulls'
`pull_started_at`). Deaths within 15 s of each other are one event (a wipe when 3+ members). Prints one row per
death event and the median/quartiles for single deaths and for wipes.
"""
import glob, json, statistics, sys
from datetime import datetime

def ts(s):
    return datetime.fromisoformat(s.replace('Z', '+00:00')).timestamp()

root = sys.argv[1] if len(sys.argv) > 1 else 'docs/reference/mplus/den-of-nalorakk'
single, wipes = [], []
for f in sorted(glob.glob(f'{root}/*.json')):
    d = json.load(open(f))
    deaths = sorted(x['approximate_died_at'] / 1000 for x in d.get('deaths') or [])
    if not deaths:
        continue
    start = ts(d['clock']['run_start_utc']) if d.get('clock', {}).get('run_start_utc') else None
    if start is None:
        continue
    starts = [ts(e['started_at']) - start for e in d.get('enemies') or [] if e.get('started_at')]
    starts += [ts(p['pull_started_at']) - start for p in d.get('pulls') or [] if p.get('pull_started_at')]
    starts.sort()
    events = []
    for t in deaths:
        if events and t - events[-1][-1] <= 15:
            events[-1].append(t)
        else:
            events.append([t])
    for ev in events:
        nxt = next((s for s in starts if s > ev[-1] + 5), None)
        gap = nxt - ev[-1] if nxt is not None else None
        kind = 'wipe' if len(ev) >= 3 else 'single'
        print(f"{f.split('/')[-1]}\t+{d['mythic_level']}\t{kind}\t{len(ev)}\t{ev[0]:.0f}s\tnext_pull_gap={'%.0f' % gap if gap is not None else '-'}s")
        if gap is not None:
            (wipes if kind == 'wipe' else single).append(gap)

for name, xs in (('single/double death', single), ('wipe (3+)', wipes)):
    if xs:
        q = statistics.quantiles(xs, n=4) if len(xs) > 1 else [xs[0]] * 3
        print(f"{name}: n={len(xs)} median={statistics.median(xs):.0f}s q1={q[0]:.0f}s q3={q[2]:.0f}s max={max(xs):.0f}s")
