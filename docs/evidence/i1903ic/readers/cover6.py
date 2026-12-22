"""cover6.py PULLS.pkl [TAG,...]: per set of pulls, bellow 6 reached with at most one dead: who gave it a raid cooldown, kills and deaths."""
import sys; from common import *
T = C.defaultdict(lambda: [0, 0, 0])
for P in load(sys.argv[1]):
    if P['nth'] != 1: continue
    for b in bellows(P):
        if b['n'] != 6 or b['dead_before'] > 1: continue
        plan = any(d['state'] == 'fired' and d.get('driver_spell') and b['t'] - 9 < x < b['t'] + 3 for x, d in P['order'])
        for k in ((P['tag'], P['run']), ('all', '')):
            r = T[k + ('planned raid cooldown' if plan else 'another raid cooldown' if b['raid'] else 'none',)]
            r[0] += 1; r[1] += P['res'] == 'kill'; r[2] += any(m['died'] for m in b['m'].values())
for k, v in sorted(T.items(), key=str): print(*k, '| pulls', v[0], 'kills', v[1], 'a death within 9 s', v[2])
