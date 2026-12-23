#!/usr/bin/env python3
"""goremaw.py DB: where Goremaw's Bite 426591 is cast against Shadow Dance 185313 (seconds to the nearest Dance start), with Shadow Blades within 5 s, uses a minute, and the finishers in the 10 s after it. Logs, then ours."""
import sys, statistics as S
from abil import refs, mpc
FIN = {196819, 319175, 280719, 441776}
def show(l, c, dur):
    g = sorted(t for t, s in c if s == 426591); d = sorted(t for t, s in c if s in (185313,)); b = [t for t, s in c if s == 121471]; f = sorted(t for t, s in c if s in FIN)
    off = [min((x - t for x in d), key=abs, default=99) for t in g]
    print(l, 'uses', len(g), f'a minute {len(g) / dur * 60:.2f}', '| the Dance starts 0-3 s after', sum(0 <= x <= 3 for x in off), 'more than 3 s after or none', sum(x > 3 or x < -8 for x in off), 'already up', sum(-8 <= x < 0 for x in off), '| finishers in 10 s', f'{S.mean(sum(0 < y - t <= 10 for y in f) for t in g):.1f}' if g else '-')
for rid, r, end in refs():
    for a, p in r.players().items():
        if p['spec'] == 'Rogue-Subtlety': show(rid, [(x[0], x[1]) for x in mpc.ref_player_casts(r, 0, end).get(a, [])], end)
o = mpc.Ours(sys.argv[1])
for P in o.parties():
    for g, m in P.members.items():
        if m['spec'] == 'Rogue-Subtlety': show(f'ours +{P.level}', [(t / 1000, s) for t, s, _, _ in mpc.dedupe_casts(mpc.our_casts(P, g, P.start, P.last, ('rotation', 'cooldown', 'item')))], (P.last - P.start) / 1000)
