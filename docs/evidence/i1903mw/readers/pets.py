#!/usr/bin/env python3
"""pets.py DB[:RUNS]: pets and guardians per specialization, the logged runs against our parties: per creature entry and ability the hits per
combat minute, the median noncritical hit that did not kill, the mean hit, the critical share, and in the logs the median before mitigation."""
import sys, collections as C, statistics as S
import abil
mpc = abil.mpc
SPECS = ['DeathKnight-Blood', 'Paladin-Holy', 'Rogue-Subtlety', 'Warrior-Arms', 'Shaman-Elemental', 'Druid-Guardian', 'Druid-Feral', 'Shaman-Restoration']
RUNS = ['26968381', '26582959', '26019547', '26976463', '27177711', '27217303', '27263458', '27596246', '27700909', '27681167', '22980036', '22537757', '26135323', '27545258', '25841969']


def cell(rows, secs):
    n = [a for a, c, k, u in rows if not c and not k and a]; u = [u for a, c, k, u in rows if not c and u]
    return (f"{len(rows) / secs * 60:7.1f} {S.median(n) if n else 0:8.0f} {S.mean([r[0] for r in rows]):8.0f} {sum(r[1] for r in rows) / len(rows) * 100:5.1f} "
            f"{S.median(u) if u else 0:8.0f}")


logs = {s: C.defaultdict(list) for s in SPECS}; lsec = C.Counter(); lrun = C.defaultdict(dict); names = {}; sp = mpc.Spells()
for rid, r, end in abil.refs(RUNS):
    pl, own = r.players(), r.owner(); act, ab = r.master(); fr = set(pl) | set(own); sp.names.update({k: n for k, n in ab.items() if n}); times = C.defaultdict(list)
    here = {s: C.defaultdict(list) for s in SPECS}
    for e in mpc.ref_damage_events(r, 0, end):
        src = e.get('sourceID'); o = src if src in pl else own.get(src)
        if e['type'] != 'damage' or o is None or e.get('targetID') in fr or pl[o]['spec'] not in logs: continue
        times[o].append(r.fs(e['timestamp']))
        if src == o: continue
        g = act[src].get('gameID', 0); names[g] = act[src].get('name'); sid = e.get('abilityGameID'); sid = 0 if sid == 1 else sid
        here[pl[o]['spec']][(g, sid)].append((e.get('amount', 0) + e.get('absorbed', 0), e.get('hitType') == 2, bool(e.get('overkill')), e.get('unmitigatedAmount', 0)))
    for o, t in times.items(): lsec[pl[o]['spec']] += mpc.combat_seconds(t)
    for s in SPECS:
        for k, v in here[s].items(): logs[s][k] += v; lrun[(s, k)][rid] = v
ours = {s: C.defaultdict(list) for s in SPECS}; osec = C.Counter(); pc = C.Counter()
for P in mpc.Ours(sys.argv[1]).parties():
    for g, m in P.members.items():
        if m['spec'] not in ours: continue
        t = []; pc[m['spec']] += 1
        for tt, _, d in P.db.rows([g], 'damage', 'done', P.start, P.last, P.run):
            if not d.get('target_entry') or d.get('reflected'): continue
            t.append(tt / 1000)
            if d.get('source_entry'): ours[m['spec']][(d['source_entry'], d.get('spell') or 0)].append((d.get('amount') or 0, bool(d.get('crit')), bool(d.get('killed')), 0))
        osec[m['spec']] += mpc.combat_seconds(t) if t else 0
for s in SPECS:
    print(f"\n== {s}: logs {lsec[s]:.0f} s, ours {osec[s]:.0f} s of {pc[s]} players")
    print(f"{'entry':>7s} {'creature':26s} {'spell':>8s} {'ability':24s} | logs: hits/min median mean crit% before mitigation | ours: the same | ratio of medians")
    for k in sorted(set(logs[s]) | set(ours[s])):
        a, b = logs[s].get(k), ours[s].get(k); med = lambda v: S.median([x[0] for x in v if not x[1] and not x[2] and x[0]] or [0])
        q = f"{med(b) / med(a):6.2f}" if a and b and med(a) else ''
        per = ' '.join(f"{r[-4:]}:{med(v):.0f}" for r, v in lrun[(s, k)].items()) if a else ''
        print(f"{k[0]:7d} {str(names.get(k[0], '?'))[:26]:26s} {k[1]:8d} {sp.name(k[1])[:24]:24s} | {cell(a, lsec[s]) if a else ' ' * 40} | {cell(b, osec[s])[:-9] if b and osec[s] else ' ' * 31} | {q:6s} | {per}")
