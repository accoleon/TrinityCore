"""replay_in.py PULLS.pkl[,MORE.pkl] OUT.txt: the recorded pulls as the replay's input: the bellows' landings, the boss's health, the times the plan was made, the own defensives pressed, the raid
cooldowns already spent at the pull, and the uses outside the plan with whether what was on the lowest member killed it (`fatal`: the ticks left less the 68k a second the plan counts)."""
import sys; from common import *
OWNS = {'Astral': ('Resto', 90, .4, 12), 'DbtS': ('Arms', 120, .3, 8), 'Feint': ('Outlaw', 15, .4, 6), 'SurvInst': ('Feral', 180, .5, 6), 'Barkskin': ('Feral', 60, .2, 8)}
S = {97462: 'Rally', 98008: 'SLT', 108280: 'HTT'}; f = open(sys.argv[2], 'w'); n = 0
for P in [p for a in sys.argv[1].split(",") for p in load(a)]:
    B = bellows(P)
    if len(B) < 5 or not P['bossmax'] or P['nth'] != 1: continue
    n += 1; print('pull', P['tag'], P['run'], P['party'], P['res'], round(P['dur'] * 1000), file=f)
    print('land', *[round(b['t'] * 1000) for b in B], file=f)
    k = P['bossmax']; pts = []; last = -9
    for x, hp in P['boss']:
        if x > last + 3 and x > 0: pts += [round(x * 1000), round(hp / k * 1e6)]; last = x
    print('boss', *pts, file=f)
    print('plans', *sorted({round(x * 1000) for x, d in P['plan'] if d['what'] in ('plan', 'expected') and x > 0}), file=f)
    for x, s, o in dedupe(P['own']):
        if o in OWNS and OWNS[o][0] == s: print('own', o, round(x * 1000), file=f)
    for x, s, r, _ in dedupe(P['raid']):
        if x < 0: print('spent', r, round(x * 1000), file=f)
    seen = []
    for x, d in P['order']:
        if d['state'] != 'fired' or x < 0: continue
        r = S[d['spell']]
        if any(a == r and x - y < 5 for y, a in seen): continue
        seen.append((x, r))
        if d.get('driver_spell'): b = min(B, key=lambda b: abs(b['t'] - x - 1.5)); print('real', r, b['n'] if b['t'] - 9 < x < b['t'] + 3.5 else 0, file=f); continue
        fatal = 0
        for s in ('Resto', 'Arms', 'Outlaw', 'Feral', 'Brew'):
            W = [e for e in P['taken'] if e[1] == s]; now = [e for e in W if x - 2 <= e[0] <= x + .05]
            if not now or now[-1][7] / now[-1][8] > .25: continue
            on = {e[2]: e for e in W if x - 3.5 < e[0] <= x and e[10] == 'periodic'}; hp = now[-1][7]; at = x
            for e in [e for e in W if x < e[0] <= x + 8 and e[10] == 'periodic' and e[2] in on]:
                hp += 68000 * (e[0] - at) - e[6]; at = e[0]; fatal |= hp <= 0
        print('off', r, round(x * 1000), fatal, file=f)
f.close(); print(n, 'pulls')
