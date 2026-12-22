"""fatal.py PULLS.pkl [TAG,...]: every raid cooldown spent outside the plan while the plan held it for a later bellow: for each member other than the tank at 25 percent health or less then,
its health against what the bleeds, spores and spikes already on it still took from it (no healing counted), and what came next."""
import sys; from common import *
tags = sys.argv[2].split(',') if len(sys.argv) > 2 else ['hv', 'hp', 'hy']; S = {97462: 'Rally', 98008: 'SLT', 108280: 'HTT'}
for P in load(sys.argv[1]):
    if P['tag'] not in tags or P['nth'] != 1: continue
    B = bellows(P); seen = []
    for x, d in P['order']:
        if d['state'] != 'fired' or d.get('driver_spell') or x < 0 or any(s == d['spell'] and x - y < 5 for y, s in seen): continue
        seen.append((x, d['spell'])); out = []
        for s in ('Resto', 'Arms', 'Outlaw', 'Feral'):
            W = [e for e in P['taken'] if e[1] == s]; b = [e for e in W if x - 2 <= e[0] <= x + .05]
            if not b or min(e[7] / e[8] for e in b) > .25: continue
            low = min(b, key=lambda e: e[7]); on = {e[2] for e in W if x - 6 < e[0] <= x and e[10] == 'periodic'}
            nxt = [e for e in W if x < e[0] <= x + 7 and e[10] == 'periodic' and e[2] in on]
            left = b[-1][7] / b[-1][8]; out.append(f"{s} {low[7]/low[8]:.0%}, then {left:.0%} against {sum(e[6] for e in nxt)/low[8]:.0%} of ticks -> {'fatal' if sum(e[6] for e in nxt) >= b[-1][7] else 'not fatal'}")
        n6 = next((b for b in B if b['n'] == 6), None)
        print(P['tag'], P['party'], P['res'], round(x), S[d['spell']], 'own row' if d['reason'] == 'own' else 'group_deadly', '|', '; '.join(out) or 'nobody at 25 percent', '| raid cooldown at bellow 6:', n6['raid'] if n6 else 'not reached')
