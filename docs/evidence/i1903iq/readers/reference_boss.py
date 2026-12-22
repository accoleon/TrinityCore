"""reference_boss.py IK_READERS_DIR: in every stored reference of The Hoardmonger, a line per Spoiled Supplies 1234233: how long the boss stands after it (its first move of more than 1.5 yd), when the tank leaves it (more than 8 yd) and
is back (within 6 yd), the first melee swing after a pause of 2 s, the tank's steps on mushrooms while it is away, the way it walked, its lowest health, health of all at the next bellow, the dispels of Toxic Spores 1234846."""
import sys, math, bisect, collections as C
sys.path.insert(0, sys.argv[1]); import ref_hits as X
REF = {'26582959': (270, 507), '7gZwzt2h9YMVcFTQ#4': (270, 526), '2hWPTdbq1fjvVR6H#24': (282, 556), '27700909': (286, 479), '27596246': (273, 539)}
for sel, (a, b) in REF.items():
    r = X.mpc.resolve_ref(sel, X.mpc.WclCache(X.mpc.runtime_root() / 'cache' / 'warcraftlogs')); pl = r.players(); fs = r.fs; P = r.positions(); tank = next(k for k, v in pl.items() if v['role'] == 'tank'); nm = {k: v['spec'].split('-')[1][:6] for k, v in pl.items()}
    dt = [e for e in r.events('DamageTaken', 'Friendlies', a, b, check=False) if e['type'] == 'damage']; ec = r.events('Casts', 'Enemies', a, b, check=False); dis = r.events('Dispels', 'Friendlies', a, b, check=False)
    src = C.Counter(e.get('sourceID') for e in dt if e.get('abilityGameID') in (1234681, 1235125)).most_common(1)[0][0]; ks = [k for k in P if k.split('.')[0] == str(src)]; bk = max(ks, key=lambda k: sum(a < q[0] < b for q in P[k])) if ks else None
    if not bk: print(sel, 'no boss rows'); continue
    B = [q for q in P[bk] if a < q[0] < b]; T = [q for q in P[f'{tank}.0'] if a < q[0] < b]; ts = [q[0] for q in T]
    bel = []; [bel.append(fs(e['timestamp'])) for e in dt if e.get('abilityGameID') in (1234681, 1235125) and not e.get('tick') and (not bel or fs(e['timestamp']) - bel[-1] > 15)]
    sup = [fs(e['timestamp']) for e in ec if e['type'] == 'cast' and e['abilityGameID'] == 1234233]; thr = [fs(e['timestamp']) for e in dt if e.get('abilityGameID') == 1234734]
    if not sup:
        for t in thr:
            if not sup or t - sup[-1] > 25: sup.append(t - 1.6)
    sw = [fs(e['timestamp']) for e in dt if e.get('targetID') == tank and e.get('abilityGameID') == 1]; sp = [(fs(e['timestamp'])) for e in dt if e.get('targetID') == tank and e.get('abilityGameID') == 1234846]
    print(f"\n## {r.label} tank {nm[tank]}, boss rows {len(B)}")
    dist = lambda q: min(((math.dist(q[1:3], x[1:3]), abs(x[0] - q[0])) for x in B[max(0, bisect.bisect([y[0] for y in B], q[0]) - 1):][:2]), key=lambda z: z[1])[0]
    for s in sup:
        i = bisect.bisect([q[0] for q in B], s); o = B[min(i, len(B) - 1)]; mv = next((q[0] - s for q in B[i:] if math.dist(q[1:3], o[1:3]) > 1.5), None); W = [(q[0] - s, dist(q)) for q in T if s <= q[0] < s + 20]
        out = next((t for t, d in W if d > 8), None); back = next((t for t, d in W if out is not None and t > out + 1 and d < 6), None); sws = [0] + [x - s for x in sw if s < x < s + 20]; gap = max(((y - x, x, y) for x, y in zip(sws, sws[1:] + [20])), default=None); nb = next((x for x in bel if x > s), None)
        way = [q for q in T if s < q[0] < s + 14]; yd = sum(math.dist(p[1:3], q[1:3]) for p, q in zip(way, way[1:])); hp = [q[4] / q[5] for q in T if s < q[0] < s + 19 and q[5]]
        D = [(round(fs(e['timestamp']) - s, 1), nm.get(e['sourceID'], 'totem'), nm.get(e['targetID'])) for e in dis if e.get('extraAbilityGameID') == 1234846 and s < fs(e['timestamp']) < s + 25]
        q = lambda v: f'{v:.1f}' if v is not None else '-'
        print(f"  supplies {s - a:5.1f}: boss first moves +{q(mv)}; tank away +{q(out)} back +{q(back)}; no melee swing from +{gap[1]:.1f} to +{gap[2]:.1f}; tank walks {yd:.0f} yd, lowest health {min(hp, default=1):.2f}; throws land {[round(t - s, 1) for t in thr if s < t < s + 10]}; bellow hits +{q(nb - s if nb else None)}; tank spore ticks {len([x for x in sp if s < x < s + 20])}; dispels {D}")
