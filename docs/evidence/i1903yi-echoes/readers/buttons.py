"""buttons.py ROWS_DIR: from the one-second cast rows of `mplus-compare align --on 246404 --step 1 --json` (LOG.tsv: a log, ours-X.tsv: a key of ours), by
specialization and number of the Overwhelming Onslaught and Echoing Maul: the share of member-casts at whose landing a pressed button stands."""
import collections as C, glob, os, re, sys
OWN = {'Astral Shift': 12, 'Die by the Sword': 8, 'Evasion': 10, 'Cloak of Shadows': 5, 'Feint': 6, 'Divine Protection': 8, 'Divine Shield': 8, 'Blur': 10, 'Barkskin': 8, 'Survival Instincts': 6,
       'Unending Resolve': 8, 'Dark Pact': 20, 'Mirror Image': 40, 'Prismatic Barrier': 60, 'Fortifying Brew': 15, 'Icebound Fortitude': 8, 'Vampiric Blood': 12, 'Dancing Rune Weapon': 12, 'Lichborne': 10,
       'Anti-Magic Shell': 5, 'Survival of the Fittest': 6, 'Aspect of the Turtle': 8, 'Dispersion': 6, 'Desperate Prayer': 10, 'Earth Elemental': 60, 'Fiery Brand': 10, 'Metamorphosis': 15, 'Ardent Defender': 8, 'Sentinel': 16, 'Ice Cold': 6}
EXT = {'Blessing of Sacrifice': 12, 'Blessing of Protection': 10, 'Guardian Spirit': 10}
GRP = {'Rallying Cry': 10, 'Aura Mastery': 8, 'Spirit Link Totem': 6, 'Darkness': 8, 'Anti-Magic Zone': 8, 'Vampiric Embrace': 12}
USE = ('Potion', 'Healthstone')
TIMES = {'Onslaught': [(20, 3), (45, 3), (85, 3), (110, 3), (150, 3), (175, 3)], 'Maul': [(9, 0), (34, 0), (74, 0), (99, 0), (139, 0), (164, 0)]}
T = C.defaultdict(lambda: [0, 0, 0, 0]); P = C.defaultdict(C.Counter); N = C.Counter(); L = C.Counter()
for f in sorted(glob.glob(sys.argv[1] + '/*.tsv')):
    side = 'ours' if os.path.basename(f).startswith('ours') else 'logs'; cast = C.defaultdict(lambda: C.defaultdict(list)); end = 0
    for r in open(f):
        a, spec, s, c = (r.rstrip('\n').split('\t') + [''])[:4]
        if side == 'logs' and a != 'log': continue
        for x in filter(None, (re.sub(r' x\d+$', '', x.strip()) for x in c.split(','))): cast[spec][x].append(float(s)); end = max(end, float(s))
    if not cast: continue
    party = {n: [t for sp in cast for t in cast[sp].get(n, [])] for n in {**EXT, **GRP}}
    for sp in cast:
        N[side, sp] += 1
        for n in OWN | EXT | GRP: P[side, sp][n] += sum(0 <= t <= end for t in cast[sp].get(n, []))
        for what, ts in TIMES.items():
            for i, (t, d) in enumerate(ts):
                if t > end: continue
                up = lambda D, src: any(x <= t + d and x + D[n] > t for n in D for x in src.get(n, []))
                q = T[side, sp, what, i + 1]; own, grp = up(OWN, cast[sp]), up(GRP, party); q[0] += 1; q[1] += own; q[2] += grp; q[3] += own or grp
print('own / group / either standing, percent of member-casts (n); an external names no target in these rows and is left out')
for what in TIMES:
    print('\n' + what); print(f"{'specialization':22}{'side':6}" + ''.join(f'{"no. " + str(i):>18}' for i in range(1, 7)))
    for sp in sorted({k[1] for k in T}):
        for side in ('logs', 'ours'):
            if N[side, sp]: print(f'{sp:22}{side:6}' + ''.join((lambda q: f'{100*q[1]//q[0]:>4}/{100*q[2]//q[0]:>3}/{100*q[3]//q[0]:>3} ({q[0]:>2})' if q[0] else ' ' * 18)(T[side, sp, what, i]).rjust(18) for i in range(1, 7)))
print('\npresses a fight')
for sp in sorted({k[1] for k in N}):
    for side in ('logs', 'ours'):
        if N[side, sp]: print(f'{sp:22}{side:6}{N[side, sp]:3} fights  ' + ', '.join(f'{n} {c / N[side, sp]:.1f}' for n, c in P[side, sp].most_common() if c))
