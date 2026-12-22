#!/usr/bin/env python3
"""Facts of the reference healer (Warcraft Logs Rq8vjW6TXLaMwYPA#1, source 3) read from the cached report pages.
Run: uv run --with click python docs/evidence/i1903dp/ref-facts.py (from the repository root)."""
import importlib.machinery, importlib.util, statistics as st, sys
from collections import Counter, defaultdict
ROOT = '/home/accoleon/wowmidnight'
sys.path.insert(0, ROOT + '/tools/lib')
l = importlib.machinery.SourceFileLoader('mc', ROOT + '/tools/mplus-compare/mplus-compare')
s = importlib.util.spec_from_loader('mc', l); mc = importlib.util.module_from_spec(s); sys.modules['mc'] = mc; l.exec_module(mc)
cache = mc.WclCache(mc.runtime_root() / 'cache' / 'warcraftlogs')
r = mc.resolve_ref('26582959', cache)
H = 3
allp = {}
for n, q in r.pages.items():
    if 'events(' not in q:
        continue
    try:
        data = cache.page(n)['data']['reportData']['report']['events']['data']
    except Exception:
        continue
    for e in data:
        if e.get('sourceID') == H and e.get('fight', 1) == 1:
            k = (e['timestamp'], e['type'], e.get('abilityGameID'), e.get('targetID'), e.get('amount'), bool(e.get('tick')))
            if k not in allp or len(e) > len(allp[k]):
                allp[k] = e
E = sorted(allp.values(), key=lambda e: e['timestamp'])
crit = lambda e: e.get('hitType') == 2
norm = lambda e: (e['amount'] + (e.get('overheal') or 0)) / (2.15 if crit(e) else 1)
W = []; on = None
for e in E:
    if e.get('abilityGameID') == 114052:
        if e['type'] == 'applybuff': on = e['timestamp']
        if e['type'] == 'removebuff' and on: W.append((on, e['timestamp'])); on = None
inside = lambda t: any(a <= t <= b for a, b in W)
heals = lambda i: [e for e in E if e.get('abilityGameID') == i and e['type'] == 'heal']
hw = heals(77472)
a = [e for e in hw if inside(e['timestamp'])]; b = [e for e in hw if not inside(e['timestamp'])]
print(f'Healing Wave 77472 heals inside Ascendance: {sum(map(crit, a))} of {len(a)} critical; outside: {sum(map(crit, b))} of {len(b)}')
pairs = []; i = 0
while i < len(hw):
    j = i + 1
    while j < len(hw) and hw[j]['timestamp'] - hw[i]['timestamp'] <= 60: j += 1
    if j - i > 1:
        v = sorted((norm(e) for e in hw[i:j]), reverse=True); pairs += [x / v[0] for x in v[1:]]
    i = j
print(f'Healing Wave copies landing with a larger heal: {len(pairs)}, median {st.median(pairs):.2f} of it (critical hits divided by 2.15)')
rt = [e for e in E if e.get('abilityGameID') == 61295 and e['type'] == 'cast']
used = set(); extra = []
for h in (e for e in heals(61295) if not e.get('tick')):
    m = [c for c in rt if abs(c['timestamp'] - h['timestamp']) <= 150 and c.get('targetID') == h['targetID'] and id(c) not in used]
    if m: used.add(id(m[0]))
    else: extra.append(h['timestamp'])
gaps = [sum(x < c['timestamp'] <= y + 150 for c in rt) for x, y in zip(extra, extra[1:])]
print(f'Riptide 61295: {len(rt)} casts, {len(extra)} extra Riptides; casts from one extra to the next: {dict(sorted(Counter(gaps).items()))}')
for t in (x[0] for x in W):
    px = [t - x for x in extra if abs(t - x) <= 60]; pc = [t - c['timestamp'] for c in rt if 0 <= t - c['timestamp'] <= 60]
    if px: print(f'  Ascendance start {px[0]} ms after an extra Riptide, {pc[-1:] } ms after a Riptide cast')
# 0 or few criticals means the spell cannot crit
for i, name in ((379, 'Earth Shield'), (382024, 'Earthliving'), (462425, 'Tidewaters'), (382311, 'Ancestral Awakening'), (462384, 'Spouting Spirits')):
    v = heals(i); print(f'{name} {i}: {sum(map(crit, v))} of {len(v)} critical')
el = defaultdict(list)
for e in heals(382024): el[e['targetID']].append(e['timestamp'])
g = defaultdict(list)
for e in heals(379):
    if e.get('maxHitPoints'):
        p = 100 * (e['hitPoints'] - e['amount']) / e['maxHitPoints']
        g[('90-100' if p >= 90 else '75-90' if p >= 75 else '50-75' if p >= 50 else '0-50', any(abs(x - e['timestamp']) < 2000 for x in el[e['targetID']]))].append(norm(e))
print('Earth Shield 379 median heal by target health percent, without / with Earthliving on the target:')
for k in ('90-100', '75-90', '50-75', '0-50'):
    print(f'  {k}: ' + ' / '.join(f'{st.median(g[(k, w)]):.0f} (n {len(g[(k, w)])})' if g[(k, w)] else '-' for w in (False, True)))
print('Critical heal over the normal heal of the same target within 2.5 s, target at full health:')
for i, name in ((73921, 'Healing Rain'), (382024, 'Earthliving'), (61295, 'Riptide')):
    by = defaultdict(list); R = []
    for e in heals(i):
        if e.get('maxHitPoints') and (e['hitPoints'] - e['amount']) / e['maxHitPoints'] > .985:
            by[(e['targetID'], bool(e.get('tick')))].append(e)
    for L in by.values():
        for x, y in zip(L, L[1:]):
            if crit(x) != crit(y) and y['timestamp'] - x['timestamp'] < 2500:
                hi, lo = (x, y) if crit(x) else (y, x); full = lambda e: e['amount'] + (e.get('overheal') or 0); R.append(full(hi) / full(lo))
    print(f'  {name} {i}: median {st.median(R):.3f} (n {len(R)})')
