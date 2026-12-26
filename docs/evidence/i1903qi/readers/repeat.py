#!/usr/bin/env python3
"""repeat.py - every log in the cache, every enemy ability aimed at one player: how often the next cast goes to the same player, same caster and another caster."""
import importlib.util, importlib.machinery, sys, collections as C, pickle
W = '/home/accoleon/wowmidnight/'; sys.path[:0] = [W+'tools/lib', W+'tools/mplus-compare']
l = importlib.machinery.SourceFileLoader('mc', W+'tools/mplus-compare/mplus-compare'); s = importlib.util.spec_from_loader('mc', l); mc = importlib.util.module_from_spec(s); sys.modules['mc'] = mc; l.exec_module(mc)
K = pickle.load(open('/home/accoleon/.claude-personal/jobs/dfafac33/tmp/an/tombcasts.pkl', 'rb')); cache = mc.WclCache('/home/accoleon/wowmidnight-runtime/cache/warcraftlogs')
T = C.defaultdict(C.Counter); N = {}
for key in sorted(K, key=str):
    r = mc.resolve_ref(str(key), cache); pl = r.players(); act, ab = r.master()
    B = C.defaultdict(list)
    for e in r.events('Casts', 'Enemies', check=False):
        if e['type'] == 'cast' and e.get('targetID') in pl and e['abilityGameID'] != 1:
            B[e['abilityGameID']].append((r.fs(e['timestamp']), (e['sourceID'], e.get('sourceInstance', 1)), e['targetID'])); N[e['abilityGameID']] = ab.get(e['abilityGameID'])
    for sp, A in B.items():
        A.sort(); T[sp]['casts'] += len(A); lastby = {}
        for j, a in enumerate(A):
            tank = pl[a[2]]['spec'].split('-')[-1] in ('Blood', 'Guardian', 'Brewmaster', 'Vengeance') or 'Protection' in pl[a[2]]['spec']; T[sp]['tank'] += tank
            if a[1] in lastby and a[0]-lastby[a[1]][0] < 30: T[sp]['one n'] += 1; T[sp]['one same'] += lastby[a[1]][2] == a[2]
            o = [b for b in A[:j] if b[1] != a[1] and .05 < a[0]-b[0] < 6]
            if o: T[sp]['two n'] += 1; T[sp]['two same'] += o[-1][2] == a[2]
            lastby[a[1]] = a
for sp, c in sorted(T.items(), key=lambda x: -x[1]['casts']):
    if c['one n']+c['two n'] >= 40: print(f"{sp} {(N[sp] or {}).get('name') if isinstance(N[sp], dict) else N[sp]}: casts {c['casts']} at the tank {100*c['tank']/c['casts']:.0f}% | one caster next: same {c['one same']} of {c['one n']} | another caster within 6 s: same {c['two same']} of {c['two n']}")
