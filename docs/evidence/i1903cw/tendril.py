#!/usr/bin/env python3
"""Twisted Horror's Tendril per spec from the slice's Ppm.log (`spells.ppm` lines with timestamps) and the telemetry's stand rows.

Devastating Power stacks are rebuilt from the log: a Tendril proc adds one stack, a first strike on a new target three, each
stack lasting 15 s, at most 20 (SpellAuraOptions CumulativeAura 20, SpellDuration 8). Per spec: stacks gained a minute while
fighting (the minutes holding a Tendril roll), procs a minute, first strikes a minute and their new-target share, and in the
first stand (the tank's first `pull chain stand` row of the party) the stacks at +0/+15/+30 s and the procs of the first 30 s
(rolls and expected procs per proc, the gap between procs).
usage: tendril.py PPM_LOG DB RUN [--skip SFX,...]"""
import collections, datetime, json, re, sqlite3, statistics, sys

log, db, run = sys.argv[1], sys.argv[2], int(sys.argv[3])
skip = set(sys.argv[sys.argv.index('--skip') + 1].split(',')) if '--skip' in sys.argv else set()
SPEC = {'Viadok': 'Brewmaster', 'Kukokarn': 'Restoration', 'Tuflashor': 'Feral', 'Tretrarrei': 'Arms', 'Saedraglia': 'Outlaw'}
ts_re = re.compile(r'^(\S+) DEBUGTwisted Horror\'s Tendril: (\S+) (.*)$')
proc_re = re.compile(r'proc after (\d+) rolls, expected ([\d.]+), longest gap ([\d.]+) s')
fs_re = re.compile(r'first strike on .* by \d+: (new target|struck before)')

def spec_of(name):
    for base, spec in SPEC.items():
        if name.startswith(base):
            return spec, name[len(base):]
    return None, None

events = collections.defaultdict(list)   # name -> [(t_ms, kind, info)]
for line in open(log, errors='replace'):
    m = ts_re.match(line.rstrip('\n'))
    if not m:
        continue
    t = datetime.datetime.strptime(m.group(1), '%Y-%m-%d_%H:%M:%S').replace(tzinfo=datetime.timezone.utc).timestamp() * 1000
    name, rest = m.group(2), m.group(3)
    if (p := proc_re.search(rest)):
        events[name].append((t, 'proc', (int(p.group(1)), float(p.group(2)), float(p.group(3)))))
    elif (f := fs_re.search(rest)):
        events[name].append((t, 'fs', f.group(1) == 'new target'))

c = sqlite3.connect(f'file:{db}?mode=ro', uri=True)
stand = {}
for g, name in c.execute("select guid,name from bot where class=10"):
    st = c.execute("select min(t) from event where guid=? and run_id=? and feature='pull' and type='chain' and json_extract(payload,'$.result')='stand'", (g, run)).fetchone()[0]
    if st:
        stand[name[len('Viadok'):]] = st

def stacks_at(ev, t):
    drops = []
    for et, kind, info in ev:
        if et > t:
            break
        drops = [d for d in drops if d > et]
        add = 1 if kind == 'proc' else (3 if info else 0)
        drops = sorted(drops + [et + 15000] * add)[-20:]
    return sum(1 for d in drops if d > t)

per = collections.defaultdict(lambda: collections.defaultdict(list))
for name, ev in sorted(events.items()):
    spec, sfx = spec_of(name)
    if not spec or sfx in skip:
        continue
    ev.sort(key=lambda e: e[0])
    minutes = len({int(t // 60000) for t, _, _ in ev})
    procs = [e for e in ev if e[1] == 'proc']
    fs = [e for e in ev if e[1] == 'fs']
    new = sum(1 for e in fs if e[2])
    o = per[spec]
    o['parties'].append(sfx)
    o['procs/min'].append(len(procs) / minutes)
    o['first strikes/min'].append(len(fs) / minutes)
    o['new-target share'].append(new / len(fs) if fs else 0)
    o['stacks gained/min'].append((len(procs) + 3 * new) / minutes)
    st = stand.get(sfx)
    if st is None:
        continue
    for off in (0, 15, 30):
        o[f'stacks @+{off}'].append(stacks_at(ev, st + off * 1000))
    win = [e for e in procs if st <= e[0] < st + 30000]
    o['stand procs in 30 s'].append(len(win))
    o['stand new first strikes in 30 s'].append(sum(1 for e in fs if st <= e[0] < st + 30000 and e[2]))
    o['stand rolls/proc'].extend(e[2][0] for e in win)
    o['stand expected/proc'].extend(e[2][1] for e in win)
    times = [e[0] for e in procs if st - 1 <= e[0] < st + 30000]
    o['stand gap between procs s'].extend((b - a) / 1000 for a, b in zip(times, times[1:]))

rows = ['parties', 'procs/min', 'first strikes/min', 'new-target share', 'stacks gained/min', 'stacks @+0', 'stacks @+15', 'stacks @+30',
        'stand procs in 30 s', 'stand new first strikes in 30 s', 'stand rolls/proc', 'stand expected/proc', 'stand gap between procs s']
specs = ['Brewmaster', 'Restoration', 'Feral', 'Arms', 'Outlaw']
print('term'.ljust(34) + ''.join(s.rjust(16) for s in specs))
for r in rows:
    cells = []
    for s in specs:
        v = per[s].get(r, [])
        if r == 'parties':
            cells.append(str(len(v)))
        elif not v:
            cells.append('-')
        else:
            cells.append(f'{statistics.median(v):.2f} ({min(v):.1f}-{max(v):.1f})' if len(v) > 1 else f'{v[0]:.2f}')
    print(r.ljust(34) + ''.join(x.rjust(16) for x in cells))
print('cells: median (min-max) over the parties; per-proc rows over every proc in the stand windows')
