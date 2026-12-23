#!/usr/bin/env python3
"""stacks.py SPEC BUFF SPELLS NEED [RUNS]: the logged applications of a buff (its stacks, what was cast just before each) and the median noncritical hit before the
target's modifiers by its stacks, among the hits under the buffs NEED and not under NOT (`185422,!121471`)."""
import sys, bisect, collections as C, statistics as S
from abil import refs, mpc, RUNS
spec, buff = sys.argv[1], int(sys.argv[2]); ids = list(map(int, sys.argv[3].split(','))); need = [x for x in sys.argv[4].split(',') if x]; runs = sys.argv[5].split(',') if len(sys.argv) > 5 else RUNS
yes = {int(x) for x in need if x[0] != '!'}; no = {int(x[1:]) for x in need if x[0] == '!'}; sp = mpc.Spells(); pool = C.defaultdict(lambda: C.defaultdict(list))
for rid, r, end in refs(runs):
    pl = r.players(); me = [a for a, p in pl.items() if p['spec'] == spec]
    if not me: continue
    try: bf = [e for e in r.events('Buffs', 'Friendlies', 0, end, check=False) if e.get('targetID') in me and e.get('abilityGameID') == buff]
    except mpc.Fail as x: print(rid, str(x)[:100]); continue
    if not bf: print('==', rid, 'no buff events'); continue
    sp.names.update({k: n for k, n in r.master()[1].items() if n})
    casts = sorted((r.fs(e['timestamp']), e['abilityGameID']) for e in r.events('Casts', 'Friendlies', 0, end) if e.get('sourceID') in me and e['type'] == 'cast')
    seq = []; n = 0; why = C.Counter(); mx = C.Counter()
    for e in bf:
        t = r.fs(e['timestamp'])
        if e['type'] == 'applybuff': n = 1
        elif e['type'] == 'applybuffstack': n = e.get('stack', n + 1)
        elif e['type'] == 'removebuff': mx[n] += 1; n = 0
        elif e['type'] == 'removebuffstack': n = e.get('stack', n - 1)
        seq.append((t, n)); i = bisect.bisect_right(casts, (t + .03, 0)) - 1
        if n and i >= 0: why[(n, sp.name(casts[i][1]) if t - casts[i][0] < .5 else '-')] += 1
    print('==', rid, r.label, 'event types', dict(C.Counter(e['type'] for e in bf)), 'most stacks', sorted(mx.items())); print('   last cast before each count:', why.most_common(12))
    for e in mpc.ref_damage_events(r, 0, end):
        if e['type'] != 'damage' or e.get('sourceID') not in me or e.get('abilityGameID') not in ids or e.get('hitType') == 2 or not e.get('unmitigatedAmount'): continue
        b = {int(x) for x in (e.get('buffs') or '').split('.') if x}
        if not yes <= b or b & no: continue
        t = r.fs(e['timestamp']); i = bisect.bisect_right(seq, (t - .001, 99)) - 1
        pool[e['abilityGameID']][(rid, seq[i][1] if i >= 0 else 0)].append(e['unmitigatedAmount'])
for s, v in pool.items():
    norm = C.defaultdict(list)
    for (rid, k), x in sorted(v.items()): norm[k].append(f'{rid}: n {len(x)} {S.median(x):.0f} (10% {sorted(x)[len(x)//10]:.0f})')
    print(sp.name(s), s)
    for k, x in sorted(norm.items()): print('   stacks', k, ' | '.join(x))
