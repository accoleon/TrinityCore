#!/usr/bin/env python3
"""persec4.py NAME=DIR... (with1 without1 without2 with2): processors of the dungeon maps by the second of the key, their part without BotAI::UpdateAI
and Unit::_UpdateSpells alone; the host's load and the other servers' processors over the same seconds."""
import collections, contextlib, io, os, runpy, sqlite3, statistics as st, sys
BINS = [(0, 30), (30, 60), (60, 90), (90, 120), (120, 150), (150, 180), (180, 210), (210, 250), (0, 250)]
def load(d):
    sys.argv = ['a', d, d + '/worldserver', '--under', 'InstanceMap::Update(unsigned int)']
    with contextlib.redirect_stdout(io.StringIO()): g = runpy.run_path(os.path.join(os.path.dirname(os.path.abspath(__file__)), 'analyze.py'))
    db = sqlite3.connect(d + '/ev.sqlite'); starts = [r[0] for r in db.execute('select started_ms from keystone_run order by 1')]; t0 = st.median(starts)
    sym, R = g['sym'], g['R']; under = {}; C = {k: collections.Counter() for k in ('all', 'map', 'bot', 'spells')}; i = 0
    while i + 2 <= len(R):
        n = R[i] >> 32; t = R[i+1]
        if n == 0 or i + 2 + n > len(R): break
        k = tuple(R[i+2:i+2+n]); i += 2 + n
        if k not in under:
            names = [sym(p, j == 0) for j, p in enumerate(k)]
            under[k] = tuple(any(x in s for s in names) for x in ('InstanceMap::Update(', 'BotAI::UpdateAI', 'Unit::_UpdateSpells('))
        s = int((t - t0) // 1000); C['all'][s] += 1
        m, b, u = under[k]
        if m: C['map'][s] += 1; C['bot'][s] += b; C['spells'][s] += u
    cpu = {}; prev = None
    for l in open(d + '/cpu.txt'):
        p = l.split(); now = float(p[0]) * 1000; cur = {x.split(':')[0]: int(x.split(':')[1]) for x in p[1:]}
        if prev and now > prev[0]: cpu[int((now - t0) // 1000)] = sum(v - prev[1].get(k, 0) for k, v in cur.items()) / 1e9 / ((now - prev[0]) / 1000)
        prev = (now, cur)
    hz = os.sysconf('SC_CLK_TCK'); host = {}; prev = None; own = 'wow-%s-worldserver'
    for l in open(d + '/host.txt'):
        p = l.split(); now = float(p[0]); busy = int(p[2]); cur = {x.rsplit(':', 1)[0]: int(x.rsplit(':', 1)[1]) for x in p[3:]}
        if prev and now > prev[0]:
            dt = now - prev[0]
            oth = {n: max(0, v - prev[2][n]) / hz / dt for n, v in cur.items() if n in prev[2] and not n.startswith('wow-i1914')}
            host[int((now * 1000 - t0) // 1000)] = (float(p[1]), (busy - prev[1]) / hz / dt, sum(oth.values()), len([1 for v in oth.values() if v > 0.5]))
        prev = (now, busy, cur)
    span = [s for s in range(250) if s in cpu]; scale = sum(cpu[s] for s in span) / max(1, sum(C['all'][s] for s in span))
    last = max(C['all'])
    return dict(n=len(starts), C=C, scale=scale, cpu=cpu, host=host, last=last, t0=t0)
D = {}
for a in sys.argv[1:]:
    n, d = a.split('=', 1); D[n] = load(d)
names = list(D)
def val(n, key, lo, hi):
    d = D[n]; c = d['C']
    f = (lambda s: c['map'][s] - c['bot'][s]) if key == 'rest' else (lambda s: c[key][s])
    return sum(f(s) for s in range(lo, hi)) / (hi - lo) * d['scale']
W1, B1, B2, W2 = names
for key, title in (('map', 'dungeon maps, all'), ('rest', 'dungeon maps without BotAI::UpdateAI'), ('bot', 'BotAI::UpdateAI'), ('spells', 'Unit::_UpdateSpells (inclusive)')):
    print(f'\n{title}: processors (processor seconds a second) by the second of the key')
    print(f'{"seconds":>9}' + ''.join(f'{n:>10}' for n in names) + f'{"with":>9}{"without":>9}{"change":>9}{"spread with":>13}{"spread without":>16}{"pair1":>8}{"pair2":>8}')
    for lo, hi in BINS:
        v = {n: val(n, key, lo, hi) for n in names}; w = (v[W1] + v[W2]) / 2; b = (v[B1] + v[B2]) / 2
        print(f'{lo:>4}-{hi:<4}' + ''.join(f'{v[n]:10.3f}' for n in names) + f'{w:9.3f}{b:9.3f}{100*(w/b-1):+8.1f}%{100*abs(v[W1]-v[W2])/w:12.1f}%{100*abs(v[B1]-v[B2])/b:15.1f}%{100*(v[W1]/v[B1]-1):+7.1f}%{100*(v[W2]/v[B2]-1):+7.1f}%')
print('\nhost and other work over seconds 0-250 of the key: median (min-max)')
print(f'{"set":<10}{"load 1 min":>20}{"host busy processors":>26}{"other worldservers, processors":>34}{"others busy":>13}{"own process":>13}')
for n in names:
    h = [D[n]['host'][s] for s in range(250) if s in D[n]['host']]
    fmt = lambda i: f'{st.median(x[i] for x in h):.1f} ({min(x[i] for x in h):.1f}-{max(x[i] for x in h):.1f})'
    print(f'{n:<10}{fmt(0):>20}{fmt(1):>26}{fmt(2):>34}{st.median(x[3] for x in h):>13}{sum(D[n]["cpu"].get(s,0) for s in range(250))/250:13.3f}')
for n in names: print(f"{n}: {D[n]['n']} keys, {1000*D[n]['scale']:.3f} ms of processor time a sample, samples up to second {D[n]['last']}")
with open(os.path.join(os.path.dirname(sys.argv[0]) if False else '.', 'persecond.tsv'), 'w') as f:
    f.write('second\t' + '\t'.join(f'{n}_{k}' for n in names for k in ('map', 'rest', 'spells', 'load', 'others')) + '\n')
    for s in range(250):
        row = [str(s)]
        for n in names:
            h = D[n]['host'].get(s, (float('nan'),) * 4)
            row += [f"{val(n, 'map', s, s+1):.2f}", f"{val(n, 'rest', s, s+1):.2f}", f"{val(n, 'spells', s, s+1):.3f}", f'{h[0]:.1f}', f'{h[2]:.2f}']
        f.write('\t'.join(row) + '\n')
