# The stage of the set from i1903oc's: python3 mkstage.py > set.stage
import re, sys, json, subprocess, collections as C
from lg import load
T = '/home/accoleon/wowmidnight/stacks/active/i1903ph/tree/docs/evidence/i1903oc/set.stage'
parts, cur = [], []
party = False
for l in open(T).read().split('\n'):
    # A part ends with its party block.
    if party and l and not l.startswith('  '):
        parts.append(cur); cur, party = [], False
    party = party or l.startswith('party ')
    cur.append(l)
parts.append(cur)
base = {}
def cd(sp):
    if sp not in base:
        o = json.loads(subprocess.run(['/home/accoleon/wowmidnight/dev-tools/wowdb2/bin/wowdb2', '--json', 'find', 'SpellCooldowns', '--where', f'SpellID={sp}'], capture_output=True, text=True).stdout or '[]')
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
        if r >= 3: out[sp].append((ab, r))
    return out
for route, run, copies, done, at in (('log-24460440', 24460440, 8, 18, 588.0), ('blood', 26968381, 3, 28, float(sys.argv[1]))):
    p = next(p for p in parts if any(l == '  keystone_route ' + route for l in p)); txt0 = '\n'.join(l for l in p if not l.startswith('  cooldown '))
    L = left(run, at); print(route, dict(L), file=sys.stderr)
    for j in range(copies):
        txt = txt0
        names = re.findall(r'^bot (\S+)', txt, re.M)
        spec = {m[0]: m[1] + '-' + m[2] for m in re.findall(r'^bot (\S+) .*?(\w+) (\w+) 90$', txt, re.M)}
        lines = ''.join(f'\n  cooldown {b} {ab} {r}' for b, sp in spec.items() for ab, r in next((v for k, v in L.items() if k.replace(' ', '') == sp), []))
        txt = re.sub(r'  pulls_done \d+', f'  pulls_done {done}' + lines, txt)
        for nm in names: txt = re.sub(r'\b' + nm + r'\b', nm[:-1] + 'aeiounlr'[j], txt)
        print(txt)
