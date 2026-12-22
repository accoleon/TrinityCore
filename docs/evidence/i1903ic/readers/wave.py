"""wave.py PULLS.pkl [nth]: per first pull the raid cooldown at each bellow and who ordered it (p the plan, r the reactive planner, o the bot's own row), the uses at no bellow, deaths within 9 s of a bellow,
the first death; then the counts over the pulls."""
import sys; from common import *; from collections import Counter
tot = Counter(); P = [p for p in load(sys.argv[1]) if p['nth'] == 1]
for p in sorted(P, key=lambda p: p['party']):
    B = bellows(p); R = [r for r in dedupe(p['raid'])]; fired = [(x, d) for x, d in p['order'] if d['state'] == 'fired']; used = set(); cells = []
    who = lambda x, r: next(('p' if d.get('driver_spell') else 'r' for y, d in fired if abs(x - y) < 2.5 and {97462: 'Rally', 98008: 'SLT', 108280: 'HTT'}[d['spell']] == r), 'o')
    for b in B:
        got = [(r, who(x, r)) for i, (x, s, r, _) in enumerate(R) if b['t'] - 9 < x < b['t'] + 3.5 and not used.add(i)]
        dead = [s for x, s, *_ in p['died'] if b['t'] - .2 <= x <= b['t'] + 9]
        cells.append(f"{b['n']}:{'+'.join(r + '/' + w for r, w in got) or '-'}{' [' + ' '.join(dead) + ']' if dead else ''}")
        tot['reached', b['n']] += 1; tot['covered', b['n']] += bool(got); tot['died', b['n']] += bool(dead)
        for r, w in got: tot['by ' + w] += 1
    off = [f"{r}/{who(x, r)}@{x:.0f}" for i, (x, s, r, _) in enumerate(R) if x > 0 and i not in used]
    for o in off: tot['off a bellow ' + o.split('/')[1][0]] += 1
    first = p['died'][0] if p['died'] else None; tot[p['res']] += 1
    print(p['party'], p['res'], f"{p['dur']:.0f} s", ' '.join(cells), '| at no bellow', ' '.join(off) or '-', '| first death', f"{first[1]} {first[0]:.0f} s" if first else '-', '| deaths', len(p['died']))
print(len(P), 'pulls', tot['kill'], 'kills', sorted(round(p['dur']) for p in P if p['res'] == 'kill'), 's')
n = sorted({k[1] for k in tot if isinstance(k, tuple)})
print('bellow: raid cooldown / a death within 9 s / reached ', ' '.join(f"{i}: {tot['covered', i]}/{tot['died', i]}/{tot['reached', i]}" for i in n if i > 1))
print({k: v for k, v in tot.items() if isinstance(k, str)})
