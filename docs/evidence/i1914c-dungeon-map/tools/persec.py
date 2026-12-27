#!/usr/bin/env python3
"""persec.py NAME=DIR...: processor time of the dungeon maps by the second of the key. DIR holds prof.raw, prof.maps, worldserver, cpu.txt, ev.sqlite, set/perf.txt.
The time of a thread comes from its schedstat (cpu.txt); the share of dungeon maps in it from the samples of prof.raw below InstanceMap::Update."""
import bisect, collections, contextlib, io, runpy, sqlite3, statistics as st, sys, os
BINS = [(0, 30), (30, 60), (60, 90), (90, 120), (120, 150), (150, 180), (180, 210), (210, 250)]
def load(d):
    sys.argv = ['a', d, d + '/worldserver', '--under', 'InstanceMap::Update(unsigned int)']
    with contextlib.redirect_stdout(io.StringIO()): g = runpy.run_path(os.path.join(os.path.dirname(os.path.abspath(__file__)), 'analyze.py'))
    db = sqlite3.connect(d + '/ev.sqlite'); starts = [r[0] for r in db.execute('select started_ms from keystone_run order by 1')]
    t0 = st.median(starts)
    sym, R = g['sym'], g['R']; under = {}; per, allp = collections.Counter(), collections.Counter(); i = 0; bot = collections.Counter()
    while i + 2 <= len(R):
        n = R[i] >> 32; t = R[i+1]
        if n == 0 or i + 2 + n > len(R): break
        k = tuple(R[i+2:i+2+n]); i += 2 + n
        if k not in under:
            names = [sym(p, j == 0) for j, p in enumerate(k)]
            under[k] = (any('InstanceMap::Update(' in s for s in names), any('BotAI::UpdateAI' in s for s in names))
        s = int((t - t0) // 1000); allp[s] += 1
        if under[k][0]:
            per[s] += 1
            if under[k][1]: bot[s] += 1
    # schedstat: the whole process a second
    cpu = {}; prev = None
    for l in open(d + '/cpu.txt'):
        p = l.split(); now = float(p[0]) * 1000; cur = {x.split(':')[0]: int(x.split(':')[1]) for x in p[1:]}
        if prev and now > prev[0]: cpu[int((now - t0) // 1000)] = sum(v - prev[1].get(k, 0) for k, v in cur.items()) / 1e9 / ((now - prev[0]) / 1000)
        prev = (now, cur)
    span = [s for s in range(0, 250) if s in cpu]
    scale = sum(cpu[s] for s in span) / max(1, sum(allp[s] for s in span))
    return dict(n=len(starts), per={s: per[s] * scale for s in range(-5, 260)}, bot={s: bot[s] * scale for s in range(-5, 260)}, cpu=cpu, scale=scale)
D = {}
for a in sys.argv[1:]:
    n, d = a.split('=', 1); D[n] = load(d)
names = list(D); print('processors used by the dungeon maps, mean over the seconds of the key\n' + f'{"seconds":>10}' + ''.join(f'{n:>12}{"bot code":>10}{"rest":>8}' for n in names) + ('   change  of the rest' if len(names) > 1 else ''))
for lo, hi in BINS + [(0, 250)]:
    r = f'{lo:>4}-{hi:<5}'; v = []
    for n in names:
        a = sum(D[n]['per'][s] for s in range(lo, hi)) / (hi - lo); b = sum(D[n]['bot'][s] for s in range(lo, hi)) / (hi - lo); v.append((a, a - b)); r += f'{a:12.3f}{b:10.3f}{a-b:8.3f}'
    if len(v) > 1: r += f'   {100*(v[-1][0]/v[0][0]-1):+5.1f} % {100*(v[-1][1]/v[0][1]-1):+5.1f} %'
    print(r)
for n in names: print(f"{n}: {D[n]['n']} keys, {1000*D[n]['scale']:.3f} ms of processor time a sample, whole process {sum(v for s, v in D[n]['cpu'].items() if 0 <= s < 250)/250:.3f} processors")
