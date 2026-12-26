#!/usr/bin/env python3
"""picks.py DB:RUN ... - each cast's target: had it hurt this caster before, how many members had, and the share of each spec."""
import sys, sqlite3, json, collections
from surge import ours, D
C = collections.Counter(); S = collections.Counter(); K = collections.Counter(); byn = collections.Counter(); alone = 0
for arg in sys.argv[1:]:
    p, run = arg.split(':'); c = sqlite3.connect(f'file:{p}?mode=ro', uri=True)
    for (ks, i, s), k in zip(c.execute('select id,instance_id,started_ms from keystone_run where run_id=? order by id', (run,)).fetchall(), ours(arg)):
        mem = {g: (sp, ro) for g, sp, ro in c.execute('select guid,spec,role from keystone_member where keystone_run=?', (ks,))}
        for g, (sp, ro) in mem.items(): K[sp] += len(k['auras'])
        first = {}
        units = {a[3] for a in k['auras'] if a[3]}
        for u in units:
            for g, t in c.execute('select guid,min(t) from damage_done where run_id=? and instance_id=? and target=? group by guid', (run, i, u)): first[u, g] = (t-s)/1000
        for a in k['auras']:
            S[mem.get(a[2], ('?',))[0]] += 1
            if not a[3]: C['no caster']+=1; continue
            before = {g for g in mem if first.get((a[3], g), 9e9) < a[0] and mem[g][1] != 'tank'}
            C['target had hurt it' if a[2] in before else 'target had not hurt it'] += 1; byn[len(before)] += 1
print(dict(C)); print('members (no tank) that had hurt the caster before its cast:', dict(sorted(byn.items())))
print('share of the casts in keys with this spec:', {sp: f'{100*S[sp]/K[sp]:.0f}% of {K[sp]}' for sp in K if K[sp]})
