"""Seconds without an own direct attack, by the hits (both sides alike). gaps.py DB SPEC: share of the seconds outside bursts in gaps over 2 s, per place and count."""
from out import *
KIT = {'Warrior-Arms': {'Cleave', 'Execute', 'Mortal Strike', 'Heroic Strike', 'Overpower', 'Colossus Smash', 'Bladestorm', 'Slam'},
  'Shaman-Elemental': {'Earthquake', 'Lava Burst', 'Chain Lightning', 'Elemental Blast', 'Voltaic Blaze', 'Lightning Bolt', 'Frost Shock'},
  'DeathKnight-Blood': {'Death Strike', 'Blood Boil', 'Heart Strike', 'Vampiric Strike', 'Marrowrend', "Death's Caress"},
  'Rogue-Subtlety': {'Black Powder', 'Eviscerate', 'Shuriken Storm', 'Backstab', "Goremaw's Bite", 'Secret Technique', 'Shadowstrike', 'Coup de Grace', 'Eviscerate (Coup de Grace)'}}
def acts(s, spec):
    ts = sorted({round(d[0], 2) for d in s.dmg if d[1] == spec and d[0] >= 0 and SPELLS.name(d[2]) in KIT[spec]} | {round(c[0], 2) for c in s.casts if c[1] == spec and c[0] >= 0 and SPELLS.name(c[2]) in KIT[spec]})
    return ts
def lost(s, spec, lim=2.0):
    """seconds in o past lim without an act: {second: gap start}"""
    o = seconds(s, spec); ts = acts(s, spec); out = {}
    for a, z in zip(ts, ts[1:]):
        if z - a > lim:
            for x in range(int(a + 1.4) + 1, int(z)):
                if x in o: out[x] = (a, z)
    return o, out
if __name__ == '__main__':
    spec = sys.argv[2]
    R_ = {}
    for name, S in ((MAIN[0], [log(MAIN[0])]), (MAIN[1], [log(MAIN[1])]), ('all', logs(spec)), ('ours', ours(sys.argv[1]))):
        n = C.Counter(); g = C.Counter()
        for s in S:
            o, l = lost(s, spec)
            for x, (p, b_) in o.items(): n[p] += 1; n[BINS[b_]] += 1; n['all'] += 1
            for x in l: g[o[x][0]] += 1; g[BINS[o[x][1]]] += 1; g['all'] += 1
        R_[name] = (n, g, len(S))
    for k in sorted({k for r in R_.values() for k in r[0]}, key=str):
        print(f'{str(k):22}', '  '.join(f'{nm} {100 * g[k] / max(n[k], 1):4.0f}% ({g[k] / m:4.0f}s)' for nm, (n, g, m) in R_.items()))
