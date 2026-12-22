"""The seeds of `bot_gather_incoming` against the references: what one creature deals the other members (and the tank) a second while it fights, with and without the
hits it lands outside a fight of its own. usage: uv run ... incoming.py"""
import collections, statistics as st, refs
A = refs.A; m = A.mpc()
RUNS = ('26582959', '22980036', '27700909', '27681167', '27596246'); LV = {'26582959': 24, '22980036': 21, '27700909': 22, '27681167': 23, '27596246': 25}
SEED = {250478: (104463, 341486), 241911: (100943, 154286), 241869: (199463, 74598), 241876: (99283, 60603), 245146: (178794, 180103), 241816: (78086, 104253), 245855: (163490, 153689), 241813: (87965, 17949), 241872: (95172, 0), 241874: (72013, 1395), 245143: (172222, 0), 245145: (117140, 0), 241808: (165629, 0), 245139: (28319, 0), 245190: (92960, 0)}
ALL = collections.defaultdict(dict); SP = collections.defaultdict(dict)
for rid in RUNS:
    R = m.resolve_ref(rid, m.WclCache(m.runtime_root() / 'cache' / 'warcraftlogs')); ac, _ = R.master(); tank = next(i for i, p in R.players().items() if p['role'] == 'tank')
    name, out, F, dps, b = refs.rows(rid, m); by = collections.defaultdict(list); f = 1.1 ** (24 - LV[rid])
    for x in F.values(): by[x[3]].append((x[0], x[1]))
    T = collections.defaultdict(lambda: [0.0] * 4); AB = collections.Counter()
    for e in R.events('DamageTaken', 'Friendlies', 0, None, check=False):
        g = ac.get(e.get('sourceID'), {}).get('gameID'); t = R.fs(e['timestamp'])
        if g not in SEED or g not in by or e.get('targetID') not in R.players(): continue
        amt = (e.get('unmitigatedAmount') and (e.get('amount') or 0) + (e.get('absorbed') or 0) or 0); inside = any(lo - 1 <= t <= hi + 1 for lo, hi in by[g]); o = e['targetID'] != tank
        T[g][(2 if inside else 0) + o] += amt
        if o: AB[g, inside, (ac.get(-1) or {}).get('x') or e.get('abilityGameID')] += amt
    for g, w in by.items():
        if g in SEED:
            s = sum(hi - lo for lo, hi in w); ALL[g][rid] = (T[g][2] * f / s, T[g][3] * f / s, (T[g][3] + T[g][1]) * f / s, s)
    if rid == '26582959': print('others, by ability inside / outside a fight, M (+24):', {g: [(k[2], round(v / 1e6, 1)) for k, v in AB.most_common() if k[0] == g and k[1] == i][:3] for g in (250478, 241911, 245146) for i in (0,)}, {g: [(k[2], round(v / 1e6, 1)) for k, v in AB.most_common() if k[0] == g and k[1]][:3] for g in (250478, 241911, 245146)})
print('| entry | seed tank k/s | +24 in its fights | five runs, median | seed others k/s | +24 in its fights | five runs, median | +24 with the hits outside a fight |\n|' + '---|' * 8)
for g, r in sorted(ALL.items()):
    a = r.get('26582959', (0, 0, 0, 0)); md = lambda i: st.median(x[i] for x in r.values())
    print(f"| {g} | {SEED[g][0] / 1e3:.0f} | {a[0] / 1e3:.0f} | {md(0) / 1e3:.0f} | {SEED[g][1] / 1e3:.0f} | {a[1] / 1e3:.0f} | {md(1) / 1e3:.0f} | {a[2] / 1e3:.0f} |")
