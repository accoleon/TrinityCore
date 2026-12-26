"""Loa Speaker Nanea by 10 s from the party's first blow on her: damage a second of each member and creatures struck. nanea.py DB [PLACE]"""
from base import *
pl = sys.argv[2] if len(sys.argv) > 2 else 'Loa Speaker Nanea'
for s in [log(m) for m in MAIN] + ours(sys.argv[1]):
    if pl not in s.places: continue
    a, z = s.places[pl]; sp = sorted({d[1] for d in s.dmg}); D = C.defaultdict(C.Counter); tg = C.defaultdict(C.Counter)
    for d in s.dmg:
        if a <= d[0] < z: k = int((d[0] - a) // 10); D[k][d[1]] += d[3]; tg[k][s.ent.get(d[4]) if s.ent else 0] += d[3]
    print(f'\n{s.name} {a:.0f}-{z:.0f}', sp)
    for k in range(int((z - a) // 10) + 1): print(f'{k * 10:4}', *(f'{D[k][q] / 1e4:6.0f}' for q in sp), '  ', {e: round(v / 1e4) for e, v in tg[k].most_common(4)})
