#!/usr/bin/env python3
"""crit_split.py DB:RUNS: critical share on trash with the logged ability mix, by whether the party's Heroism ran and by the creatures struck round the hit
(1-3, 4-7, 8+): the reference, the other logs, ours."""
import sys, math, bisect, collections as C
sys.path.insert(0, __file__.rsplit('/docs/evidence', 1)[0] + '/docs/evidence/i1903mw/readers')
import abil
mpc = abil.mpc; SP = ['Rogue-Subtlety', 'Warrior-Arms', 'Shaman-Elemental']; L = {2825, 32182, 80353, 390386}; BOSS = {241812, 244100, 246404}
R = C.defaultdict(lambda: C.defaultdict(lambda: [0, 0]))
def add(side, spec, rows, casts):
    s = C.defaultdict(set)
    for t, a, c, g, b in rows: s[int(t)].add(g)
    for t, a, c, g, b in rows:
        if b: continue
        n = len(set().union(*[s.get(int(t) + k, set()) for k in (-1, 0, 1)])); k = '1-3' if n < 4 else '4-7' if n < 8 else '8+'
        h = any(x <= t < x + 40 for x in casts)
        for key in (('all', ''), ('heroism', h), ('creatures', k), ('no heroism', k) if not h else ('with heroism', k)):
            x = R[(side, spec, key)][a]; x[0] += 1; x[1] += c
for rid, r, end in abil.refs():
    pl = r.players(); fr = set(pl) | set(r.owner()); act, _ = r.master()
    cs = [t for v in mpc.ref_player_casts(r, 0, end).values() for t, x, _, _ in v if x in L]; D = C.defaultdict(list)
    for e in mpc.ref_damage_events(r, 0, end):
        i = e.get('sourceID')
        if e['type'] == 'damage' and i in pl and pl[i]['spec'] in SP and e.get('targetID') not in fr and e.get('amount'):
            D[pl[i]['spec']].append((r.fs(e['timestamp']), e['abilityGameID'], e.get('hitType') == 2, (e['targetID'], e.get('targetInstance', 0)), act.get(e['targetID'], {}).get('gameID') in BOSS))
    for s, v in D.items(): add('ref' if rid == '26968381' else 'other', s, v, cs)
db = mpc.Ours(sys.argv[1])
for P in db.parties():
    cs = []; D = {}
    for g, m in P.members.items():
        cs += [(t - P.start) / 1000 for t, _, d in db.rows([g], 'metrics', 'aura', P.start, P.last, P.run) if d.get('spell') in L and d.get('what') == 'apply']
        if m['spec'] in SP and m['spec'] != 'x':
            D[m['spec']] = [((t - P.start) / 1000, d.get('spell') or 1, bool(d.get('crit')), d['target_guid'], d['target_entry'] in BOSS) for t, _, d in db.rows([g], 'damage', 'done', P.start, P.last, P.run) if d.get('target_entry') and d.get('amount') and not d.get('reflected') and not d.get('source_entry')]
    for s, v in D.items(): add('ours', s, v, cs)
for s in SP:
    for key in sorted({k[2] for k in R if k[1] == s}, key=str):
        for base in ('ref', 'other'):
            A, B = R[(base, s, key)], R[('ours', s, key)]
            ks = [a for a in A if A[a][0] >= 25 and B.get(a, [0])[0] >= 25 and 0.05 < R[(base, s, ('all', ''))][a][1] / R[(base, s, ('all', ''))][a][0] < 0.95]
            w = sum(A[a][0] for a in ks)
            if w < 300: continue
            p = lambda X: sum(A[a][0] / w * X[a][1] / X[a][0] for a in ks); se = math.sqrt(sum((A[a][0] / w) ** 2 * .25 * (1 / A[a][0] + 1 / B[a][0]) for a in ks))
            print(f"{s:17s} {key[0] + ' ' + str(key[1]):18s} {base:5s} {p(A) * 100:5.1f} ours {p(B) * 100:5.1f} difference {(p(B) - p(A)) * 100:+5.1f} +- {se * 100:.1f}  hits {sum(v[0] for v in A.values())} / {sum(v[0] for v in B.values())}")
