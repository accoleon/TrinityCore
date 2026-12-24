#!/usr/bin/env python3
"""The abilities on the creatures' Wowhead pages, classified from client data: spells.py <work dir> <id>... -> kinds.json
V cast on the victim, B the caster's bolt, S cast on self, H heal at low health, P aura it always has."""
import json, os, subprocess, sys
here = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, here)
from parse import page
os.chdir(sys.argv[1])
use = {}
for i in sys.argv[2:]:
    p = page(int(i))
    for a in (p['ab'] if p else []):
        if 'id' in a:
            use.setdefault(a['id'], []).append(int(i))
ids = sorted(use)
cache = json.load(open('spells.json')) if os.path.exists('spells.json') else {}
todo = [str(i) for i in ids if str(i) not in cache]
for k in range(0, len(todo), 100):
    r = json.loads(subprocess.run(['/home/accoleon/wowmidnight/dev-tools/wowdb2/bin/wowdb2', 'spell', *todo[k:k + 100], '--json'], capture_output=True, text=True).stdout)
    for s in r['spells']:
        cache[str(s['id'])] = s
json.dump(cache, open('spells.json', 'w'))
kinds = {}
HURT_AURA = {3, 5, 7, 12, 25, 26, 27, 33, 53, 87, 89, 118, 270}
HURT_EFFECT = {2, 9, 31, 58, 96, 121, 98, 144}
ENEMY = {6, 25, 53, 63, 77}
AREA = {15, 16, 24, 54, 104, 110, 129, 134}
SKIP_EFFECT = {5, 28, 36, 50, 76, 156, 171}
for i in ids:
    s = cache.get(str(i))
    if not s or not s.get('effects'):
        continue
    ef = [e for e in s['effects'] if e.get('difficulty') in ('any', None, 0)] or s['effects']
    m = (s.get('misc') or [{}])[0]
    cast, rng, dur = m.get('cast_ms') or 0, m.get('range') or 0, m.get('duration_ms') or 0
    if cast > 6000 or any(e.get('Effect') in SKIP_EFFECT for e in ef):
        continue
    targets = {t for e in ef for t in (e.get('ImplicitTarget1'), e.get('ImplicitTarget2')) if t}
    hurt = any(e.get('Effect') in HURT_EFFECT or (e.get('Effect') == 6 and e.get('EffectAura') in HURT_AURA) for e in ef)
    heal = any(e.get('Effect') == 10 or (e.get('Effect') == 6 and e.get('EffectAura') == 8) for e in ef)
    if hurt and targets & ENEMY:
        kinds[i] = 'B' if cast >= 1000 and rng >= 30 else 'V'
    elif hurt and targets & AREA:
        kinds[i] = 'S'
    elif heal and targets <= {1, 21}:
        kinds[i] = 'H'
    elif not hurt and targets == {1} and dur > 0 and any(e.get('Effect') == 6 and e.get('EffectAura') in (13, 34, 47, 49, 79, 99, 138, 319) for e in ef):
        kinds[i] = 'S'
names = {i: cache[str(i)].get('name', '') for i in kinds}
json.dump({str(i): [kinds[i], names[i]] for i in kinds}, open('kinds.json', 'w'))
print(len(ids), 'spells on the pages,', len(kinds), 'used:', {k: sum(1 for v in kinds.values() if v == k) for k in 'VBSH'})
