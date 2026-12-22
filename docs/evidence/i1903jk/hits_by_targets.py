"""Median hit that is not critical, no cooldown up, scaled to attack power, by the enemies the same strike hit: party run 9 against the
+24 reference and the pool of the same dungeon. `ref_den.pkl r9.pkl` of i1903jl."""
import pickle, sys, statistics as st, collections as C, bisect
ref = pickle.load(open(sys.argv[1], 'rb')); ob = list(pickle.load(open(sys.argv[2], 'rb'))['bots'].values())
CD = {'Warrior-Arms': {107574: 21, 167105: 14, 227847: 8}, 'Rogue-Outlaw': {13750: 26, 51690: 4}, 'Druid-Feral': {5217: 16, 102543: 31}}
SP = {'Warrior-Arms': {7384: 'Overpower', 845: 'Cleave', 12294: 'Mortal Strike', 260798: 'Execute', 1464: 'Slam', 315961: 'Dreadnaught', 446005: 'Reap the Storm', 445579: "Slayer's Strike", 1300660: 'Concussive Slam', 0: 'melee', 262115: 'Deep Wounds', 388539: 'Rend'},
      'Rogue-Outlaw': {22482: 'Blade Flurry', 0: 'melee', 86392: 'Main Gauche', 2098: 'Dispatch', 271881: 'Blade Rush', 193315: 'Sinister Strike'},
      'Druid-Feral': {106785: 'Swipe', 5221: 'Shred', 0: 'melee', 22568: 'Ferocious Bite', 1822: 'Rake', 391710: 'Rampant Ferocity'}}
BIN = [(1, 1), (2, 3), (4, 5), (6, 8), (9, 40)]
for sp in SP:
    aps = st.median([b['ap'] for b in ob if b['spec'] == sp and b['ap']]); T = C.defaultdict(lambda: C.defaultdict(list)); S = C.defaultdict(list)
    for side, rows in (('ref24', [x for x in ref if x['spec'] == sp and x['label'].startswith('Rq8v')]), ('pool', [x for x in ref if x['spec'] == sp and not x['label'].startswith('Rq8v')]), ('ours', [b for b in ob if b['spec'] == sp])):
        for x in rows:
            f = aps / x['ap'] if side != 'ours' and x['ap'] else 1; bad = set()
            for c in x['casts']:
                if c[1] in CD[sp]: bad |= set(range(int(c[0]), int(c[0]) + CD[sp][c[1]] + 1))
            vol = C.defaultdict(set)
            for d in x['dmg']: vol[(d[1], round(d[0] * 5))].add(d[3])
            hs, last = [], -9
            for t in sorted(d[0] for d in x['dmg'] if d[1] == 1269383):
                if t - last > .3: hs.append(t); last = t
            for d in x['dmg']:
                if d[1] not in SP[sp] or d[4] or int(d[0]) in bad or d[2] <= 0: continue
                n = len(vol[(d[1], round(d[0] * 5))]); b = next(i for i, (lo, hi) in enumerate(BIN) if lo <= n <= hi)
                k = bisect.bisect_left(hs, d[0] - .02) - bisect.bisect_left(hs, d[0] - 30)
                T[(d[1], b)][side].append(d[2] * f / 1000); S[side].append(k)
                if sp == 'Warrior-Arms' and d[1] in (7384, 845, 12294) and n <= 3: T[(d[1], 'stacks %d' % min(k, 5))][side].append(d[2] * f / 1000)
    print('###', sp, *(['Master of Warfare stacks at a hit, mean:', {k: round(st.mean(v), 2) for k, v in S.items()}] if sp == 'Warrior-Arms' else []))
    for (s, b), v in sorted(T.items(), key=lambda q: (list(SP[sp]).index(q[0][0]), str(q[0][1]))):
        if len(v['ours']) < 20 or len(v['pool']) + len(v['ref24']) < 15: continue
        m = {k: st.median(v[k]) if len(v[k]) > 9 else None for k in ('ref24', 'pool', 'ours')}
        print(f"{SP[sp][s]:16s} {b if isinstance(b, str) else '%d-%d enemies' % BIN[b]:14s}", ' '.join(f"{k} {m[k]:.1f} ({len(v[k])})" if m[k] else f"{k} -" for k in m), 'ours/ref24 %s ours/pool %s' % tuple('%.2f' % (m['ours'] / m[k]) if m[k] else '-' for k in ('ref24', 'pool')))
