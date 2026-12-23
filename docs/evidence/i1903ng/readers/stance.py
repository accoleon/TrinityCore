#!/usr/bin/env python3
"""stance.py DB:RUNS: the share of the Arms Warrior's hits and combat seconds in Defensive Stance 386208, trash and bosses apart, and the stance's spans: logs, then ours."""
import sys, collections as C
sys.path.insert(0, __file__.rsplit('/docs/evidence', 1)[0] + '/docs/evidence/i1903mw/readers')
import abil
mpc = abil.mpc; BOSS = {241812, 244100, 246404}
def show(name, hits, sw, end):
    sw.sort(); spans = []; cur = None
    for t, d in sw:
        if d and cur is None: cur = t
        if not d and cur is not None: spans.append((cur, t)); cur = None
    if cur is not None: spans.append((cur, end))
    inn = lambda t: any(a <= t < b for a, b in spans); n = {b: [0, 0, set(), set()] for b in (0, 1)}
    for t, b in hits:
        x = n[b]; i = inn(t); x[0] += 1; x[1] += i; x[2].add(int(t)); 
        if i: x[3].add(int(t))
    print(f"{name:14s} trash {100 * n[0][1] / max(1, n[0][0]):4.1f}% of hits, {100 * len(n[0][3]) / max(1, len(n[0][2])):4.1f}% of seconds | bosses {100 * n[1][1] / max(1, n[1][0]):4.1f}%, {100 * len(n[1][3]) / max(1, len(n[1][2])):4.1f}% | {len(spans)} spans " + ' '.join(f'{a:.0f}+{b - a:.0f}' for a, b in spans[:40]), flush=True)
for rid, r, end in abil.refs():
    pl = r.players(); act, _ = r.master(); cs = mpc.ref_player_casts(r, 0, end)
    for i, p in pl.items():
        if p['spec'] != 'Warrior-Arms': continue
        h = [(r.fs(e['timestamp']), act.get(e['targetID'], {}).get('gameID') in BOSS) for e in mpc.ref_damage_events(r, 0, end) if e['type'] == 'damage' and e.get('sourceID') == i and e.get('targetID') not in pl]
        show(rid, h, [(t, x == 386208) for t, x, _, _ in cs[i] if x in (386208, 386164)], end)
for P in mpc.Ours(sys.argv[1]).parties():
    db = mpc.Ours(sys.argv[1])
    for g, m in P.members.items():
        if m['spec'] != 'Warrior-Arms': continue
        f = lambda t: (t - P.start) / 1000
        h = [(f(t), d['target_entry'] in BOSS) for t, _, d in db.rows([g], 'damage', 'done', P.start, P.last, P.run) if d.get('target_entry') and d.get('amount')]
        show('ours ' + P.suffix, h, [(f(t), x == 386208) for t, x, _, _ in mpc.our_casts(P, g, P.start, P.last, ('rotation', 'heal', 'cooldown', 'kick')) if x in (386208, 386164)], f(P.last))
