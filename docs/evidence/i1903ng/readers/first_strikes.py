#!/usr/bin/env python3
"""first_strikes.py: Twisted Horror's Tendril in the logs: the gains of three applications at once (a first strike on a new target) by the creatures the player
struck in the 5 s before, as a share of the 5 s windows; what was hit at the gain; what single gains come a minute."""
import sys, bisect, collections as C, statistics as S
sys.path.insert(0, __file__.rsplit('/docs/evidence', 1)[0] + '/docs/evidence/i1903mw/readers')
import abil
mpc = abil.mpc; tot = C.defaultdict(lambda: C.defaultdict(lambda: [0, 0, 0]))
for rid, r, end in abil.refs():
    pl = r.players(); H = C.defaultdict(list); ev = C.defaultdict(list)
    for e in mpc.ref_damage_events(r, 0, end):
        if e['type'] == 'damage' and e.get('sourceID') in pl and e.get('targetID') not in pl: H[e['sourceID']].append((r.fs(e['timestamp']), (e['targetID'], e.get('targetInstance', 0)), e['abilityGameID']))
    for e in r.events('Buffs', 'Friendlies', 0, end, check=False):
        if e.get('abilityGameID') == 1310414 and e.get('targetID') in pl: ev[e['targetID']].append(e)
    for o, es in ev.items():
        n = 0; gone = None; three = []; one = []
        for e in es:
            t = r.fs(e['timestamp'])
            if e['type'] == 'applybuffstack':
                d = e['stack'] - n
                (three if d >= 3 else one).append(t); n = e['stack']
            elif e['type'] == 'removebuffstack': n = e['stack']
            elif e['type'] == 'applybuff':
                if n: one.append(t)
                else: n = 1; one.append(t)
            elif e['type'] == 'removebuff': gone = t
            if e['type'] == 'applybuff' and gone is not None and t - gone > .05: n = 1
        h = sorted(H[o]); ts = [x[0] for x in h]; seen = {}; 
        firsts = {}
        for t, g, a in h: firsts.setdefault(g, t)
        gaps = [round(b - a, 2) for a, b in zip(three, three[1:]) if b - a < 40]
        w = C.defaultdict(lambda: [0, 0, 0])
        for k in range(0, int(end), 5):
            x = h[bisect.bisect_left(ts, k):bisect.bisect_left(ts, k + 5)]
            if not x: continue
            c = len({g for _, g, _ in x}); b = '1' if c == 1 else '2-3' if c < 4 else '4-7' if c < 8 else '8-12' if c < 13 else '13+'
            for W in (w, tot[pl[o]['spec']]): W[b][0] += 1; W[b][1] += sum(k <= t < k + 5 for t in three); W[b][2] += sum(k <= t < k + 5 for t in one)
        # at a three-gain: the age of the newest target struck within 60 ms, whether the hit at it was on a target first struck then
        new = [min([t - firsts[g] for x, g, _ in h[bisect.bisect_left(ts, t - .06):bisect.bisect_right(ts, t + .06)]] or [99]) for t in three]
        print(rid, f"{pl[o]['spec']:20s} three-gains {len(three)} targets {len(firsts)} | newest target struck at the gain: first struck then {sum(x < .1 for x in new)}, before {sum(.1 <= x < 99 for x in new)}, none {sum(x == 99 for x in new)} | gaps {sorted(gaps)[:6]} mod5 {S.median(min(g % 5, 5 - g % 5) for g in gaps) if gaps else 0:.2f} | " + ' '.join(f'{b}:{v[1] / v[0]:.2f}' for b, v in sorted(w.items())), flush=True)
for s, w in tot.items(): print('all', s, {b: f'{v[1] / v[0]:.2f} three-gains, {v[2] / v[0] * 12:.0f} single gains a minute ({v[0]})' for b, v in sorted(w.items())})
