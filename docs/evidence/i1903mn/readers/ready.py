#!/usr/bin/env python3
"""ready.py DB: Avatar, Shadow Blades and Bladestorm in the logs and in our parties: uses per 10 minutes the player was alive with the party fighting, the seconds between two uses, and for Avatar and
Shadow Blades each use that stood ready 45 s or more, with its seconds split into dead, party out of combat (5 s without a hit) and the rest."""
import sys, statistics as S, collections as C
from abil import refs, mpc
CD = {107574: ('Avatar', 90, 'Warrior-Arms'), 121471: ('Shadow Blades', 90, 'Rogue-Subtlety'), 446035: ('Bladestorm', 0, 'Warrior-Arms')}
def cover(iv, a, b): return sum(max(0, min(y, b) - max(x, a)) for x, y in iv)
def quiet(hits, end):
    h = sorted(hits); return [(a, b) for a, b in zip([0] + h, h + [end]) if b - a > 5]
R = C.defaultdict(list)
def one(side, lbl, spell, uses, dead, q, end):
    n, cd, _ = CD[spell]; u = []
    for t in sorted(uses):
        if not u or t - u[-1] > 8: u.append(t)
    both = sorted(dead + q); m = []
    for a, b in both:
        if m and a <= m[-1][1]: m[-1] = (m[-1][0], max(b, m[-1][1]))
        else: m.append((a, b))
    act = end - sum(b - a for a, b in m); gaps = [b - a for a, b in zip(u, u[1:])]; late = []
    if cd:
        for a, b in zip(u, u[1:]):
            r = a + cd
            if b - r >= 45: d = cover(dead, r, b); idle = cover(m, r, b) - d; late.append((round(b - r), round(d), round(idle), round(b - r - d - idle)))
    R[(n, side)].append((len(u), act, gaps, late, sum(b - a for a, b in dead), lbl))
for rid, r, end in refs():
    pl = r.players(); hits = [r.fs(e['timestamp']) for e in mpc.ref_damage_events(r, 0, end) if e['type'] == 'damage' and e.get('sourceID') in pl]
    q = quiet(hits, end); casts = mpc.ref_player_casts(r, 0, end)
    try: dv = [(r.fs(e['timestamp']), e.get('targetID')) for e in r.events('Deaths', 'Friendlies', 0, end, check=False)]
    except mpc.Fail: dv = []
    for s, (n, cd, spec) in CD.items():
        for a, p in pl.items():
            if p['spec'] != spec: continue
            v = casts.get(a, []); ct = sorted(x[0] for x in v); dead = [(t, next((c for c in ct if c > t + 1), end)) for t, g in dv if g == a]
            one('log', rid, s, [x[0] for x in v if x[1] == s], dead, q, end)
o = mpc.Ours(sys.argv[1])
for P in o.parties():
    f = lambda t: (t - P.start) / 1000; end = f(P.last)
    hits = [f(t) for g in P.members for t, _, d in o.rows([g], 'damage', 'done', P.start, P.last, P.run) if d.get('target_entry')]
    q = quiet(hits, end)
    for s, (n, cd, spec) in CD.items():
        for g, m in P.members.items():
            if m['spec'] != spec: continue
            v = [(f(x[0]), x[1]) for x in mpc.our_casts(P, g, P.start, P.last, ('rotation', 'cooldown', 'item'))]; ct = sorted(x[0] for x in v)
            dead = [(f(t), next((c for c in ct if c > f(t) + 1), end)) for t in P.deaths.get(g, ())]
            one('ours', f'{P.suffix}+{P.level}', s, [t for t, a in v if a == s], dead, q, end)
for (n, side), v in sorted(R.items()):
    g = sorted(x for y in v for x in y[2]) or [0]; late = [(y[5],) + x for y in v for x in y[3]]
    print(f"{n:14s} {side:4s} players {len(v)} uses {sum(y[0] for y in v)} per 10 min alive in combat {sum(y[0] for y in v) / sum(y[1] for y in v) * 600:.1f} | s between uses 25% {g[len(g)//4]:.0f} median {S.median(g):.0f} 75% {g[len(g)*3//4]:.0f} | dead s per player {S.mean(y[4] for y in v):.0f} | ready 45 s or more: {len(late)} of {len(g)}")
    for x in late: print('     ', x[0], f'waited {x[1]} s: dead {x[2]}, party out of combat {x[3]}, fighting {x[4]}')
