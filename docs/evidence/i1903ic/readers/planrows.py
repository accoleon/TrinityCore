"""planrows.py PULLS.pkl [TAG,...]: every pull whose plan gave bellow 4 a raid cooldown or left bellow 6 without one: the re-plans before bellow 4, their reason and what they gave each bellow."""
import sys; from common import *
tags = sys.argv[2].split(',') if len(sys.argv) > 2 else ['hv', 'hp', 'hy']; S = {97462: 'Rally', 98008: 'SLT', 108280: 'HTT'}
for P in load(sys.argv[1]):
    if P['tag'] not in tags or P['nth'] != 1: continue
    B = {b['n']: b for b in bellows(P)}
    if not (4 in B and any(d['state'] == 'fired' and d.get('driver_spell') and B[4]['t'] - 9 < x < B[4]['t'] + 3 for x, d in P['order'])): continue
    print('==', P['tag'], P['party'], P['res'], {n: round(b['t']) for n, b in B.items()}); at = C.OrderedDict()
    for x, d in P['plan']:
        if d['what'] in ('plan', 'expected') and d['status'] == 'planned': at.setdefault((round(x, 1), d['reason']), []).append(f"{S.get(d['spell'], d['spell'])}@{x + d['eta_ms'] / 1000:.0f} (projected {d['projected'] / 1e6:.2f}M, weight {d['weight'] / 1e6:.2f}M)")
    for (x, r), v in at.items():
        if x < B[4]['t'] + 1: print(f'  {x:6.1f} {r}:', ' '.join(v))
