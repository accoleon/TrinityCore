#!/usr/bin/env python3
"""mkstage.py BLOOD_SOURCE SOURCE SUFFIX > set.stage: twelve parties of four routes from the sources' blocks, with new names, The Hoardmonger and every
pull before the last gather ahead of the first Glacial Revenants done, with the cooldowns their logged players have left as that gather begins."""
import json, os, re, subprocess, sys, collections as C
R = '/home/accoleon/wowmidnight'
sys.path.insert(0, R + '/stacks/active/i1903px/tree/docs/evidence/i1903ph/readers')
tag = sys.argv[3]
from lg import load
parts = []
for src in sys.argv[1:3]:
    cur, party = [], False
    for line in open(src).read().split('\n'):
        if party and line and not line.startswith('  '):
            parts.append(cur); cur, party = [], False
        party = party or line.startswith('party ')
        cur.append(line)
    parts.append(cur)
base = {}
def cd(sp):
    if sp not in base:
        o = json.loads(subprocess.run([R + '/dev-tools/wowdb2/bin/wowdb2', '--json', 'find', 'SpellCooldowns', '--where', f'SpellID={sp}'], capture_output=True, text=True).stdout or '[]')
        o = o if isinstance(o, list) else o.get('rows', o.get('matches', []))
        rs = [r.get('fields', r) for r in o if not r.get('fields', r).get('DifficultyID')]
        base[sp] = max([max(r['RecoveryTime'], r['CategoryRecoveryTime']) for r in rs] or [0]) / 1000
    return base[sp]
def left(run, a):
    o = load(run); out = C.defaultdict(list); L = C.defaultdict(list)
    for e in o['ev']['Casts', 'Friendlies']:
        if e.get('type') == 'cast' and e.get('sourceID') in o['pl']:
            L[o['pl'][e['sourceID']]['spec'], e['abilityGameID']].append(e['s'])
    for (sp, ab), ts in L.items():
        ts.sort(); b = [t for t in ts if t < a]
        if not b or cd(ab) < 40: continue
        gaps = [q - p for p, q in zip(ts, ts[1:]) if q - p > 3]
        r = round(b[-1] + min(gaps + [cd(ab)]) - a)
        if r >= 3: out[sp.replace(' ', '')].append((ab, r))
    return out
n = 0
for run, route, done, at, copies in ((23320902, 'log-23320902', 16, 530.0, 4), (23351536, 'log-23351536', 15, 470.0, 3), (26968381, 'blood', 9, 498.0, 3), (24953478, 'log-24953478', 11, 418.0, 2)):
    p = next(p for p in parts if f'  keystone_route {route}' in p)
    text = '\n'.join(l for l in p if not re.match(r'  (pulls_done|cooldown|cleared|used) ', l)).rstrip('\n')
    L = left(run, at); print(run, dict(L), file=sys.stderr)
    names = re.findall(r'^bot (\S+)', text, re.M)
    spec = {m[0]: m[1] + '-' + m[2] for m in re.findall(r'^bot (\S+) .*?(\w+) (\w+) 90$', text, re.M)}
    print(spec, file=sys.stderr)
    extra = f'\n  cleared 3207\n  pulls_done {done}' + ''.join(f'\n  cooldown {b} {ab} {r}' for b, sp in spec.items() for ab, r in L.get(sp, []))
    for _ in range(copies):
        out = text + extra
        for name in names: out = re.sub(r'\b' + name + r'\b', name[:-2] + tag + 'abcdefghijkl'[n], out)
        n += 1; print(out + '\n')
