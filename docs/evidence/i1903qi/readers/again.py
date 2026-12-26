#!/usr/bin/env python3
"""again.py - every log in the cache: does a caster pick a member that already carries another caster's aura, and how many members are alive to pick."""
import importlib.util, importlib.machinery, sys, collections as C, pickle
W = '/home/accoleon/wowmidnight/'; sys.path[:0] = [W+'tools/lib', W+'tools/mplus-compare']
l = importlib.machinery.SourceFileLoader('mc', W+'tools/mplus-compare/mplus-compare'); s = importlib.util.spec_from_loader('mc', l); mc = importlib.util.module_from_spec(s); sys.modules['mc'] = mc; l.exec_module(mc)
K = pickle.load(open('/home/accoleon/.claude-personal/jobs/dfafac33/tmp/an/tombcasts.pkl', 'rb')); cache = mc.WclCache('/home/accoleon/wowmidnight-runtime/cache/warcraftlogs')
T = C.Counter(); G = C.Counter(); R = C.Counter(); L = []
for key in sorted(K, key=str):
    try:
        r = mc.resolve_ref(str(key), cache); pl = r.players()
        A = sorted((r.fs(e['timestamp']), e.get('sourceInstance', 1), e.get('targetID')) for e in r.events('Casts', 'Enemies', check=False) if e['abilityGameID'] == 1239860 and e['type'] == 'cast')
        B = [e for e in r.events('Debuffs', 'Friendlies', check=False) if e['abilityGameID'] == 1239860]
        op = {}; S = []
        for e in B:
            k = (e['targetID'], e.get('sourceInstance', 1))
            if e['type'] == 'applydebuff': op[k] = r.fs(e['timestamp'])
            elif e['type'] == 'removedebuff' and k in op: S.append((op.pop(k), r.fs(e['timestamp']), *k))
        S.sort(); T['logs'] += 1; T['casts'] += len(A); T['auras'] += len(S)
        for j, a in enumerate(S):
            on = [b for b in S[:j] if b[1] > a[0]+.03 and b[3] != a[3]]
            if on:
                sim = min(a[0]-b[0] for b in on) < .05
                T['overlap at one instant' if sim else 'overlap later'] += 1
                if any(b[2] == a[2] for b in on): T['same member, at one instant' if sim else 'same member, later'] += 1; L.append((str(key), round(a[0], 1), 'instant' if sim else 'later', len(pl)))
        non = [q for q in pl if 'tank' not in str(pl[q].get('role', '')).lower() and pl[q]['spec'].split('-')[-1] not in ('Blood', 'Guardian', 'Brewmaster', 'Vengeance') and pl[q]['spec'] not in ('Warrior-Protection', 'Paladin-Protection')]
        last = {}; own = C.defaultdict(dict)
        for t, i, q in A:
            if q in non:
                never = [m for m in non if m not in last]
                O = sorted((m for m in last), key=lambda m: -last[m])
                R['party', len(non), 'new' if q not in last else 'rank %d of %d' % (O.index(q), len(O)), 'some new' if never else 'none new'] += 1
                o = own[i]; OO = sorted(o, key=lambda m: -o[m])
                R['own', len(non), 'new' if q not in o else 'rank %d of %d' % (OO.index(q), len(OO)), 'some new' if len(o) < len(non) else 'none new'] += 1
            last[q] = t; own[i][q] = t
        for j, a in enumerate(A):
            for b in reversed(A[:j]):
                g = a[0]-b[0]; w = 'one caster' if b[1] == a[1] else 'two casters'
                if w == 'one caster' and any(x[1] == a[1] for x in A[A.index(b)+1:j]): continue
                q = next((x for x in S if abs(x[0]-b[0]) < .3 and x[3] == b[1] and x[2] == b[2]), None)
                n = '<.05' if g < .05 else '<1.5' if g < 1.5 else '<3' if g < 3 else '<6' if g < 6 else '<12' if g < 12 else '<25' if g < 25 else None
                if n: G[w, n, 'n'] += 1; G[w, n, 'same'] += a[2] == b[2]
                if q and g > .05 and w == 'two casters' and g < 12: c = 'gone' if q[1] < a[0] else 'carried'; G['two casters', 'aura '+c, 'n'] += 1; G['two casters', 'aura '+c, 'same'] += a[2] == b[2]
        for j, a in enumerate(A):
            n = [b for b in A[:j] if a[0]-b[0] < 3 and b[1] != a[1]]
            if n: T['another cast within 3 s'] += 1; T['... on the same member'] += any(b[2] == a[2] for b in n)
    except Exception as x: print(key, repr(x)[:120])
print(dict(T)); print(L)
for w, n, z in sorted(G):
    if z == 'n': print(w, n, 'pairs', G[w, n, 'n'], 'same member', G[w, n, 'same'])

for x, n in sorted(R.items()): print(*x, n)
