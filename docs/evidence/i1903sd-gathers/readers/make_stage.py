"""The wave's stage file from two earlier ones: six parties of route blood at +21 from the entrance, four of 23320902 and two of 24460440 at +20 before their second
gather, two of 24460440 and two of 23351536 at +20 after The Hoardmonger. make_stage.py SET_WITH_BLOOD_AND_23320902 SET_WITH_THE_OTHERS OUT"""
import collections, json, re, subprocess, sys
sys.path.insert(0, '/home/accoleon/wowmidnight/stacks/active/i1903sd/tree/docs/evidence/i1903ph/readers')
from lg import load
a, b, out = sys.argv[1:4]
def blocks(path):
    lines = open(path).read().split('\n'); start, res = 0, []
    for e in [i for i, l in enumerate(lines) if l.startswith('party ')]:
        stop = e + 1
        while stop < len(lines) and lines[stop].startswith('  '): stop += 1
        res.append((lines[start:stop], lines[e].split(' ', 1)[1].split(','), next(l.split()[1] for l in lines[e:stop] if 'keystone_route' in l))); start = stop
    return res
A, B = blocks(a), blocks(b)
first = {r: next(x for x in A + B if x[2] == r) for r in ('blood', 'log-23320902', 'log-24460440', 'log-23351536')}
# Route, keys, level, the last pull that is done, the log's second the party stands there, whether The Hoardmonger is dead.
WAVE = [('blood', 6, 21, 0, 0, False), ('log-23320902', 4, 20, 7, 100, False), ('log-24460440', 2, 20, 7, 108, False),
        ('log-24460440', 2, 20, 12, 465, True), ('log-23351536', 2, 20, 15, 465, True)]
base = {}
def recovery(spell):
    if spell not in base:
        rows = json.loads(subprocess.run(['/home/accoleon/wowmidnight/dev-tools/wowdb2/bin/wowdb2', '--json', 'find', 'SpellCooldowns', '--where', f'SpellID={spell}'], capture_output=True, text=True).stdout or '[]')
        rows = rows if isinstance(rows, list) else rows.get('rows', rows.get('matches', []))
        rows = [r.get('fields', r) for r in rows if not r.get('fields', r).get('DifficultyID')]
        base[spell] = max([max(r['RecoveryTime'], r['CategoryRecoveryTime']) for r in rows] or [0]) / 1000
    return base[spell]
def left(run, second):
    o, casts, res = load(run), collections.defaultdict(list), []
    for e in o['ev']['Casts', 'Friendlies']:
        if e.get('type') == 'cast' and e.get('sourceID') in o['pl']:
            casts[o['pl'][e['sourceID']]['spec'].replace(' ', ''), e['abilityGameID']].append(e['s'])
    for (spec, spell), at in casts.items():
        at.sort(); before = [t for t in at if t < second]
        if before and recovery(spell) >= 40:
            gaps = [q - p for p, q in zip(at, at[1:]) if q - p > 3]
            if (rest := round(before[-1] + min(gaps + [recovery(spell)]) - second)) >= 3: res.append((spec, spell, rest))
    return res
text, n = ['# Sixteen keys: six of route blood at +21 from the entrance, four of 23320902 and two of 24460440 at +20 before their second gather,',
           '# two of 24460440 and two of 23351536 at +20 after The Hoardmonger.'], 0
for route, copies, level, done, second, boss in WAVE:
    L = left(int(route[4:]), second) if done else []
    for _ in range(copies):
        body, names, _r = first[route]; letter = 'abcdefghijklmnop'[n]; n += 1
        block = '\n'.join(l for l in body if not re.match(r'  (cooldown|pulls_done|cleared|dead|used) ', l) and not l.startswith('#')).strip('\n')
        block = re.sub(r'^  keystone (\d+) \d+$', rf'  keystone \1 {level}', block, flags=re.M)
        spec = {m[1] + '-' + m[2]: m[0] for m in re.findall(r'^bot (\S+) .*?(\w+) (\w+) 90$', block, re.M)}
        assert not {s for s, _, _ in L} - set(spec), (L, spec)
        extra = (['  cleared 3207'] if boss else []) + ([f'  pulls_done {done}'] if done else []) + [f'  cooldown {spec[s]} {sp} {sec}' for s, sp, sec in L]
        block = '\n'.join([block] + extra)
        for o in names:
            block = re.sub(r'\b%s\b' % o, re.sub(r'r?[xz][a-z]$', '', o)[:9] + 'sd' + letter, block)
        text += [block, '']
open(out, 'w').write('\n'.join(text) + '\n')
