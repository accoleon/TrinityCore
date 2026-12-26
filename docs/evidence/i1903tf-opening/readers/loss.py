"""loss.py DB...: where the damage of a boss's first 10 s goes against log 22980036. Each damage dealer's missing damage of a second (the log's mean of the 10 s less ours) goes to
the first cause that holds in that second: the member is out of reach of the boss (melee 10 yd, ranged 40); less than 0.65 of the carried creatures are within 10 yd of the boss;
a major cooldown of the log's first 10 s was used in the 25 s before the first blow and is not pressed in the 10 s; else other. A split by order of the causes, not a proof."""
from opening import *
MAJOR = {'Rogue-Subtlety': ['Shadow Blades', 'Secret Technique', "Goremaw's Bite"], 'Warrior-Arms': ['Avatar', 'Colossus Smash', 'Bladestorm'], 'Shaman-Elemental': ['Stormkeeper', 'Ascendance', 'Ancestral Swiftness']}
def d10(rows, q): return sum(r['D'][q] for r in rows if 0 <= r['t'] < 10)
ref_ = {}
for s, e, mem, pos, ent, first, boss in log('blood'):
    if e != 244889: ref_[e] = fight_of(s, e, mem, pos, ent, first, None, boss)[1]
for db in sys.argv[1:]:
    T = C.defaultdict(C.Counter); N = C.Counter(); tot = C.Counter()
    for s, e, mem, pos, ent, first, boss in ours(db):
        if e == 244889: continue
        try: _, rows = fight_of(s, e, mem, pos, ent, first, None, boss)
        except StopIteration: continue
        if not rows[20]['n']: continue
        N[e] += 1; K = [(q, n, r['t']) for r in rows for q, n in r['K']]
        for q, names in MAJOR.items():
            rate = d10(ref_[e], q) / 10
            spent = any(any(q == a and n == b and t < 0 for a, b, t in K) and not any(q == a and n == b and 0 <= t < 10 for a, b, t in K) for n in names)
            for r in rows:
                if not 0 <= r['t'] < 10: continue
                miss = rate - r['D'][q]; tot[e] += miss
                far = r['m'][q] is None or r['m'][q] > (40 if q.startswith('Sha') else 10)
                T[e]['out of reach' if far else 'pack away' if r['ab'] < .65 * r['n'] else 'cooldown spent before' if spent else 'other'] += miss
    print(os.path.basename(db))
    for e in T: print(f'  {BOSS[e]:20} {N[e]} fights, missing {tot[e]/N[e]:.1f} M a fight: ' + ', '.join(f'{k} {v/N[e]:.1f}' for k, v in T[e].most_common()))
