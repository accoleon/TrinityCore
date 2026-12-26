#!/usr/bin/env python3
"""mkstage.py SOURCE SUFFIX > set.stage: four parties each of three routes from SOURCE's blocks, with new names, standing after the last pull before
The Hoardmonger (`pulls_done`) with the cooldowns their logged players have left as the boss's fight begins there."""
import json, os, re, subprocess, sys, collections as C
R = '/home/accoleon/wowmidnight'
sys.path.insert(0, R + '/stacks/active/i1903px/tree/docs/evidence/i1903ph/readers')
src, tag = sys.argv[1], sys.argv[2]
from lg import load
parts, cur, party = [], [], False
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
for run, done, at in ((23320902, 10, 232.4), (24460440, 10, 245.1), (23351536, int(sys.argv[3]), 237.0)):
    p = next(p for p in parts if f'  keystone_route log-{run}' in p)
    text = '\n'.join(l for l in p if not re.match(r'  (pulls_done|cooldown|cleared|used) ', l)).rstrip('\n')
    L = left(run, at); print(run, dict(L), file=sys.stderr)
    names = re.findall(r'^bot (\S+)', text, re.M)
    spec = {m[0]: m[1] + '-' + m[2] for m in re.findall(r'^bot (\S+) .*?(\w+) (\w+) 90$', text, re.M)}
    print(spec, file=sys.stderr)
    extra = f'\n  pulls_done {done}' + ''.join(f'\n  cooldown {b} {ab} {r}' for b, sp in spec.items() for ab, r in L.get(sp, []))
    for _ in range(4):
        out = text + extra
        for name in names: out = re.sub(r'\b' + name + r'\b', name[:-2] + tag + 'abcdefghijkl'[n], out)
        n += 1; print(out + '\n')
