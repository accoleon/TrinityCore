"""The wave's stage file: twelve parties at +21 before the last gather in front of Loa Speaker Nanea, with the cooldowns their logged groups had left there.
make_stage.py CHAIN.stage RIDGE.stage OUT"""
import collections, json, pathlib, re, subprocess, sys
sys.path.insert(0, str(pathlib.Path(__file__).resolve().parents[2] / 'i1903ph/readers'))
from lg import load
chain, ridge, out = sys.argv[1:4]
WOWDB = '/home/accoleon/wowmidnight/dev-tools/wowdb2/bin/wowdb2'
# route: (stage file, logged run, last pull that is done, the log's second the gather after it begins)
START = {'log-24953478': (chain, 24953478, 36, 1207), 'blood': (chain, 26968381, 32, 1393), 'log-23320902': (ridge, 23320902, 38, 1227), 'log-24460440': (ridge, 24460440, 37, 1271)}
WAVE = ['log-24953478'] * 6 + ['log-23320902'] * 2 + ['log-24460440'] * 2 + ['blood'] * 2
base = {}


def block(path, route):
    """The bots of the file's first party on the route with the party's own block, and their names."""
    blocks = re.split(r'(?m)^(?=[a-z])', re.sub(r'(?m)^#.*\n', '', open(path).read()))
    party = next(b for b in blocks if b.startswith('party ') and re.search(rf'(?m)^  keystone_route {route}$', b))
    names = party.split('\n')[0].split(' ', 1)[1].split(',')
    party = re.sub(r'(?m)^  (cooldown|dead|pulls_done|cleared) .*\n?', '', party)
    return [next(b for b in blocks if b.startswith(f'bot {n} ')).strip('\n') + '\n' for n in names] + [party.strip('\n')], names


def recovery(spell):
    if spell not in base:
        rows = json.loads(subprocess.run([WOWDB, '--json', 'find', 'SpellCooldowns', '--where', f'SpellID={spell}'], capture_output=True, text=True).stdout or '[]')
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
        at.sort()
        before = [t for t in at if t < second]
        if before and second - before[-1] < 600 and recovery(spell) >= 40:
            gaps = [q - p for p, q in zip(at, at[1:]) if q - p > 3]
            if (rest := round(before[-1] + min(gaps + [recovery(spell)]) - second)) >= 3:
                res.append((spec, spell, rest))
    return res


LEFT = {r: left(s[1], s[3]) for r, s in START.items()}
text = ['# Twelve parties at +21 before the last gather in front of Loa Speaker Nanea: see readers/make_stage.py.', '']
for n, route in enumerate(WAVE):
    body, names = block(START[route][0], route)
    body = '\n'.join(body).strip('\n')
    spec = {(m[1] + '-' + m[2]): m[0] for m in re.findall(r'^bot (\S+) .*?(\w+) (\w+) 90$', body, re.M)}
    assert LEFT[route] and not {s for s, _, _ in LEFT[route]} - set(spec), (LEFT[route], spec)
    body += f'\n  cleared 3207,3208\n  pulls_done {START[route][2]}\n' + '\n'.join(f'  cooldown {spec[s]} {spell} {sec}' for s, spell, sec in LEFT[route])
    body = re.sub(r'(?m)^(  keystone 586) \d+', r'\1 21', body)
    for o in names:
        new = o[:-3] + 'rp' + 'abcdefghijkl'[n]
        assert len(new) <= 12
        body = re.sub(r'\b%s\b' % o, new, body)
    text += [body, '']
open(out, 'w').write('\n'.join(text) + '\n')
