"""Cooldowns a fight minute over the whole key, both sides; seconds of a fight are those in which the party strikes 0.2 M and more. cds.py DB"""
from out import *
W_ = {'Warrior-Arms': ('Colossus Smash', 'Avatar', 'Bladestorm', 'Sweeping Strikes'), 'Shaman-Elemental': ('Stormkeeper', 'Ascendance', 'Ancestral Swiftness'), 'DeathKnight-Blood': ('Dancing Rune Weapon', 'Vampiric Blood', "Reaper's Mark", 'Consumption', "Bonestorm"),
      'Rogue-Subtlety': ('Shadow Dance', 'Shadow Blades', 'Secret Technique', "Goremaw's Bite")}
def fm(s):
    p = C.Counter()
    for d in s.dmg: p[int(d[0])] += d[3]
    return sum(v >= 2e5 for v in p.values()) / 60
for spec, names in W_.items():
    print(spec)
    for lab, S in (('22980036', [log('22980036')]), ('26968381', [log('26968381')]), ('all logs', logs(spec)), ('ours', ours(sys.argv[1]))):
        m = sum(fm(s) for s in S); c = C.Counter(SPELLS.name(x[2]) for s in S for x in s.casts if x[1] == spec)
        print(f'  {lab:9} fight minutes {m / len(S):4.1f}', ' '.join(f'{q} {c[q] / m:.2f}' for q in names if c[q]))
spec = 'Warrior-Arms'     # the time from a Colossus Smash that is ready to its press: gaps between presses
for lab, S in (('logs', logs(spec)), ('ours', ours(sys.argv[1]))):
    g = []
    for s in S:
        t = [x[0] for x in s.casts if x[1] == spec and SPELLS.name(x[2]) == 'Colossus Smash']; g += [round(b_ - a) for a, b_ in zip(t, t[1:])]
    g.sort(); print(lab, 'seconds between Colossus Smashes: 10/25/50/75/90 percent', [g[int(len(g) * q)] for q in (.1, .25, .5, .75, .9)])
