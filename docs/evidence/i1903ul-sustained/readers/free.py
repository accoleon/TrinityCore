"""What makes the Shaman's spenders free: in the logs the cost at the cast and the own buffs that differ between free and paid ones; in ours the same by
power_before and the next cast's, with the auras held. free.py DB"""
from base import *
import json, bisect
SP = {'Elemental Blast': 90, 'Earthquake': 60}; spec = 'Shaman-Elemental'
F = {q: C.Counter() for q in SP}; P = {q: C.Counter() for q in SP}; NF = C.Counter(); NP = C.Counter(); tot = C.Counter(); secs = 0
for s in logs(spec):
    r = ref('log-' + s.name); g = next(a for a, p in r.players().items() if p['spec'] == spec); held = []
    for e in r.events('DamageDone', 'Friendlies', check=False):
        if e.get('sourceID') == g and e.get('buffs'): held.append((r.fs(e['timestamp']), {int(x) for x in e['buffs'].split('.') if x}))
    ht = [h[0] for h in held]; one = C.Counter()
    for e in r.events('Casts', 'Friendlies', check=False):
        if e.get('sourceID') == g and e['type'] == 'cast':
            q = SPELLS.name(e['abilityGameID'])
            if q in SP:
                c = next((c.get('cost', 0) for c in e.get('classResources') or [] if c['type'] == 11), None); one[q, c] += 1
                if c is None: continue
                t = r.fs(e['timestamp']); i = bisect.bisect_left(ht, t - .02) - 1
                b_ = held[i][1] if i >= 0 and t - ht[i] < 1.5 else set()
                if not b_: continue
                if c == 0: NF[q] += 1; F[q].update(b_)
                else: NP[q] += 1; P[q].update(b_)
    print(s.name, dict(one))
for q in SP:
    print(q, 'free', NF[q], 'paid', NP[q]); D = sorted(((F[q][b_] / max(NF[q], 1) - P[q][b_] / max(NP[q], 1), b_) for b_ in set(F[q]) | set(P[q])), key=lambda x: -abs(x[0]))[:9]
    for v, b_ in D: print(f'   {b_} {SPELLS.name(b_):28} held at free {F[q][b_] / max(NF[q], 1):.2f} at paid {P[q][b_] / max(NP[q], 1):.2f}')
d = sqlite3.connect(f'file:{sys.argv[1]}?mode=ro', uri=True)
for s in ours(sys.argv[1]):
    g = next(g for g, m in s.mem.items() if mc.SPEC_NAMES.get(m[0]) == spec); c = C.Counter(); ty = C.Counter()
    ev = [(t, k, json.loads(p)) for t, k, p in d.execute("select t,type,payload from event_row where run_id=? and guid=? and feature='rotation' and type in ('cast_verified','cast_unverified') and t between ? and ? order by t", (s.run, g, s.st, s.st + 2000000))]
    au = {a: [(t, w) for t, w in d.execute('select t,what from member_aura where guid=? and spell=? and run_id=? order by t', (g, a, s.run))] for a in (1300222, 1300219, 447244, 114050, 1219480)}
    for i, (t, k, p) in enumerate(ev):
        q = SPELLS.name(p.get('spell', 0))
        if q in SP:
            ty[q, k, p.get('reason', '')] += 1; nx = next((x[2].get('power_before') for x in ev[i + 1:i + 3] if x[2].get('power_before') is not None), None)
            if nx is not None and p.get('power_before') is not None: c[q, 'free' if nx - p['power_before'] > -SP[q] * .35 else 'paid'] += 1
    print(s.name, dict(c), dict(ty), 'aura rows', {a: C.Counter(w for _, w in v) for a, v in au.items()}, 'Stormkeeper', sum(x[1] == spec and SPELLS.name(x[2]) == 'Stormkeeper' for x in s.casts), 'Ascendance', sum(x[1] == spec and SPELLS.name(x[2]) == 'Ascendance' for x in s.casts))
