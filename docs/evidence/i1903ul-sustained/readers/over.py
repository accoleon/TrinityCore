"""Overcharge! 1300222: gains and what they paid for. Logs: free spenders against Stormkeeper and Ascendance casts; ours: gains, refreshes of an unspent one, casts between the gain and its spender. over.py DB"""
from base import *
import json, bisect
spec = 'Shaman-Elemental'
for s in logs(spec):
    c = C.Counter(SPELLS.name(x[2]) for x in s.casts if x[1] == spec); T_ = max(x[0] for x in s.casts) / 60
    r = ref('log-' + s.name); g = next(a for a, p in r.players().items() if p['spec'] == spec); free = 0; ev = []
    for e in r.events('Casts', 'Friendlies', check=False):
        if e.get('sourceID') == g and e['type'] == 'cast':
            q = SPELLS.name(e['abilityGameID']); k = next((c_.get('cost', 0) for c_ in e.get('classResources') or [] if c_['type'] == 11), None); fr = q in ('Elemental Blast', 'Earthquake') and k == 0; free += fr
            ev.append((r.fs(e['timestamp']), q, fr))
    n = C.Counter(); last = 0
    for t, q, fr in ev:
        if q in ('Lightning Bolt', 'Chain Lightning', 'Lava Burst'): last += 1
        if fr: n[min(last, 4)] += 1
        if q in ('Elemental Blast', 'Earthquake'): last = 0
    print(s.name, f'minutes {T_:.0f} Stormkeeper {c["Stormkeeper"]} Ascendance {c["Ascendance"]} Swiftness {c["Ancestral Swiftness"]} EB {c["Elemental Blast"]} EQ {c["Earthquake"]} free {free} a (Stormkeeper + Ascendance) {free / (c["Stormkeeper"] + c["Ascendance"]):.2f}; generators since the last spender at a free one {dict(sorted(n.items()))}')
d = sqlite3.connect(f'file:{sys.argv[1]}?mode=ro', uri=True)
for s in ours(sys.argv[1]):
    g = next(g for g, m in s.mem.items() if mc.SPEC_NAMES.get(m[0]) == spec)
    c = C.Counter(SPELLS.name(x[2]) for x in s.casts if x[1] == spec)
    fe = d.execute('select t,what,stacks from member_aura where guid=? and spell=1300219 and run_id=? order by t', (g, s.run)).fetchall(); oc = d.execute('select t,what,stacks,duration_ms from member_aura where guid=? and spell=1300222 and run_id=? order by t', (g, s.run)).fetchall()
    spent = sum(1 for (t, w, st) in fe if w == 1 or w == 2); exp = 0; on = None
    for t, w, *_ in oc:
        if w == 0: on = t
        elif w == 2 and on: exp += t - on > 19500; on = None
    print(s.name, 'Stormkeeper', c['Stormkeeper'], 'Ascendance', c['Ascendance'], 'EB', c['Elemental Blast'], 'EQ', c['Earthquake'], 'Flowing Elements gains', sum(w == 0 for _, w, _ in fe), 'stacks', C.Counter(st for _, w, st in fe if w == 0), 'charges gone', spent, 'Overcharge gains', sum(w == 0 for _, w, *_ in oc), 'expired', exp)
