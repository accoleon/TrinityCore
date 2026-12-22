"""orders.py PULLS.pkl [TAG,...]: every raid cooldown cast of the pulls: the bellow it stands at, who ordered it (the plan, the group_deadly window, an own row) and whether the plan held the spell for a later bellow."""
import sys; from common import *
tags = sys.argv[2].split(',') if len(sys.argv) > 2 else None; T = C.Counter(); S = {97462: 'Rally', 98008: 'SLT', 108280: 'HTT'}
for P in load(sys.argv[1]):
    if tags and P['tag'] not in tags: continue
    B = bellows(P); line = []
    fired = [(x, S.get(d['spell'], d['spell']), 'own row' if d['reason'] == 'own' else 'plan' if d.get('driver_spell') else 'deadly', d['window_id']) for x, d in P['order'] if d['state'] == 'fired']
    seen = []
    for x, s, why, w in fired:
        if x < 0 or any(s == z and x - y < 5 for y, z in seen): continue
        seen.append((x, s)); b = next((b['n'] for b in B if b['t'] - 9 <= x <= b['t'] + 3), None); after = next((round(x - b['t']) for b in reversed(B) if b['t'] < x), None)
        held = {}
        for y, d in P['plan']:
            if y > x - .2: break
            if S.get(d.get('spell')) == s:
                h = y + d['eta_ms'] / 1000
                if d['what'] in ('plan', 'expected'): held[round(h / 8)] = h if d['status'] == 'planned' else None
                elif d['what'] == 'outcome': held.pop(round(h / 8), None)
        later = sorted(h for h in held.values() if h and h > x + 5)
        low = min([e[7] / e[8] for e in P['taken'] if x - 2 <= e[0] <= x and e[1] != 'Brew'] or [1])
        T[why, 'at bellow %s' % b if b else 'between', 'plan held it for later' if later and why != 'plan' else ''] += 1
        line.append(f"{x:.0f} {s} {why} " + (f"b{b}" if b else f"+{after}s") + (f" (planned at {later[0]:.0f}, lowest {low:.0%})" if later and why != 'plan' else ''))
    print(P['tag'], P['run'], P['party'], P['nth'], P['res'], round(P['dur']), '|', '; '.join(line), '| first death', round(min([x for x, *_ in P['died']] or [0])))
for k, v in sorted(T.items(), key=lambda z: str(z)): print(v, *k)
