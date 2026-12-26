"""Warding Incense 1271545: from which second to which each player of a log, or of a key, holds it, by the buffs of its blows. incense.py DB"""
from held import *
for s in logs() + ours(sys.argv[1]):
    out = {}
    for spec in sorted({c[1] for c in s.dmg}):
        a, _ = act(s, spec); on = [x for x in sorted(a) if 1271545 in a[x]]; sp = []
        for x in on:
            if sp and x - sp[-1][1] < 60: sp[-1][1] = x
            else: sp.append([x, x])
        out[spec.split('-')[1]] = ' '.join(f'{p}-{q}' for p, q in sp) or '-'
    hm = s.places.get('The Hoardmonger', [0])[0]
    burn = [(round(c[0]), c[1].split('-')[1]) for c in s.casts if c[2] in (1271538,)]
    print(f'{s.name:9} boss1 {hm:4.0f} end {max(d[0] for d in s.dmg):5.0f} burns {burn}', out)
