#!/usr/bin/env python3
"""crit.py DB[:RUNS] [SPEC...]: the critical share of the hits that can crit, bosses and trash apart, each logged ability weighted by its logged hits:
the reference run, the other logs, ours; with the standard error of the difference. Then per ability."""
import sys, math, collections as C
import abil
mpc = abil.mpc
specs = sys.argv[2:] or ['Rogue-Subtlety', 'Warrior-Arms', 'Shaman-Elemental', 'DeathKnight-Blood', 'Paladin-Holy']
BOSS = {}
db = mpc.Ours(sys.argv[1]); bosses = {n for (n,) in db.q("select distinct entry from encounter_target where max_health > (select 3 * avg(max_health) from encounter_target)")}
sp = mpc.Spells(); R = {k: C.defaultdict(lambda: [0, 0]) for k in ('ref', 'other', 'ours')}
for rid, r, end in abil.refs(abil.RUNS):
    pl, own = r.players(), r.owner(); act, ab = r.master(); fr = set(pl) | set(own); sp.names.update({k: n for k, n in ab.items() if n})
    for e in mpc.ref_damage_events(r, 0, end):
        src = e.get('sourceID'); o = src if src in pl else own.get(src)
        if e['type'] != 'damage' or o is None or pl[o]['spec'] not in specs or e.get('targetID') in fr or not e.get('amount'): continue
        b = act.get(e['targetID'], {}).get('subType') == 'Boss'
        if b: bosses.add(act[e['targetID']].get('gameID'))
        x = R['ref' if rid == '26968381' else 'other'][(pl[o]['spec'], b, src != o, sp.name(0 if e['abilityGameID'] == 1 else e['abilityGameID']))]; x[0] += 1; x[1] += e.get('hitType') == 2
for P in db.parties():
    for g, m in P.members.items():
        if m['spec'] not in specs: continue
        for t, _, d in db.rows([g], 'damage', 'done', P.start, P.last, P.run):
            if not d.get('target_entry') or d.get('reflected') or not d.get('amount'): continue
            x = R['ours'][(m['spec'], d['target_entry'] in bosses, bool(d.get('source_entry')), sp.name(d.get('spell') or 0))]; x[0] += 1; x[1] += bool(d.get('crit'))
for s in specs:
    for pet in (False, True):
        for b in (True, False):
            for base in ('ref', 'other'):
                ks = [k for k in R[base] if k[0] == s and k[1] == b and k[2] == pet and R[base][k][0] >= 40 and R['ours'][k][0] >= 40 and 0.02 < R[base][k][1] / R[base][k][0] < 0.98]
                w = sum(R[base][k][0] for k in ks)
                if not w: continue
                p = lambda side: sum(R[base][k][0] / w * R[side][k][1] / R[side][k][0] for k in ks)
                se = math.sqrt(sum((R[base][k][0] / w) ** 2 * (0.25 / R[base][k][0] + 0.25 / R['ours'][k][0]) for k in ks))
                print(f"{s:20s} {'pets ' if pet else ''}{'bosses' if b else 'trash':6s} {base:5s} {p(base) * 100:5.1f}  ours {p('ours') * 100:5.1f}  difference {(p('ours') - p(base)) * 100:+5.1f} +- {se * 100:.1f}")
for s in specs:
    print('\n' + s)
    for k in sorted({k[2:] for side in R for k in R[side] if k[0] == s}, key=lambda k: -sum(R['ref'][(s, b, *k)][0] for b in (0, 1))):
        v = [[R[side][(s, bool(b), *k)] for b in (1, 0)] for side in ('ref', 'other', 'ours')]
        if sum(x[0] for x in v[2]) < 40: continue
        print(f"{('pet ' if k[0] else '') + k[1][:34]:40s}" + ' | '.join(' '.join(f"{x[1] / x[0] * 100 if x[0] else 0:5.1f} of {x[0]:6d}" for x in y) for y in v))
