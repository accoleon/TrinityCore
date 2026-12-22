"""The Shado-Pan tree and Exploding Keg's talents in logged Brewmasters.  usage: shado_ref.py wcl-talents.json"""
import json, bisect, collections as C, statistics as st, sys
o = json.load(open(sys.argv[1])); q = lambda v: [round(x, 3) for x in st.quantiles(v, n=10)] if len(v) > 3 else v
ab = lambda e, k, i: [x for x in e[k] if x['abilityGameID'] == i]
gain, per, sp, ot, wall, wgap, wsp, aoe, ek, ekd, etc, fotf, fper, dbg = C.Counter(), C.Counter(), [], C.Counter(), C.Counter(), [], [], C.Counter(), C.Counter(), [], C.Counter(), C.Counter(), [], []
coef = C.defaultdict(list); lag = []; cdr = []; ektr = C.Counter(); base = C.Counter(); ekn = []; fdur = C.Counter(); ekw = []
for r in o:
    e = r['ev']; T = set(r['talents']); vers = 1 + r['ci']['versatilityDamageDone'] / 5400
    cast = {i: [x['timestamp'] for x in ab(e, 'casts', i)] for i in (121253, 115181, 325153, 1263438, 1262765, 132578)}
    for i in (450617, 451250, 388867, 325153, 1262159, 1262765, 386959, 1263667, 148187):
        for x in ab(e, 'dmg', i):
            if x.get('hitType') == 1 and x.get('unmitigatedAmount') and x.get('attackPower'): coef[i].append(x['unmitigatedAmount'] / x['attackPower'] / vers)
    if 450615 in T:
        st_ = 0; aa = [(x['timestamp'], x.get('hitType')) for x in ab(e, 'dmg', 1)]; at = [a[0] for a in aa]
        for x in ab(e, 'buffs', 451021):
            n = x.get('stack', 1) if x['type'] != 'removebuff' else 0
            if n > st_:
                i = bisect.bisect_left(at, x['timestamp'] - 60); near = aa[i][1] if i < len(at) and abs(at[i] - x['timestamp']) <= 60 else None
                gain[n - st_ if n < 30 else 'cap', {1: 'hit', 2: 'crit', None: 'no swing'}.get(near, near), 'One Versus Many' if any(a in T for a in (450988,)) else '-'] += 1
            st_ = n
        base[len(aa)] += 0
        F = [x['timestamp'] for x in ab(e, 'dmg', 450617)]; S = [x['timestamp'] for x in ab(e, 'dmg', 451250)]
        SS = sorted(set(S)); per_ks = 0
        for t in cast[115181]:
            nz = any(0 <= t - y <= 25000 for y in cast[132578]); k = any(abs(t - y) < 1600 for y in cast[121253])
            if not k: wall['Niuzao' if nz else 'none', sum(1 for f in F if -20 <= f - t <= 1600)] += 1
        for t in cast[121253]:
            g = [f for f in F if 0 <= f - t <= 6000]
            if g: lag.append(g[0] - t)
        d = [b - a for a, b in zip(F, F[1:]) if 0 < b - a < 400]; sp += d; per['strikes'] += len(F); per['area hits'] += len(S); per['area waves'] += len(SS)
    if 325153 in T:
        P = [x['timestamp'] for x in ab(e, 'dmg', 388867)]
        for t in cast[325153]:
            land = [x['timestamp'] for x in ab(e, 'dmg', 325153) if 0 <= x['timestamp'] - t <= 3000]; lt = land[0] if land else t
            g = [x for x in P if -50 <= x - t <= 6000]; ek[len(land)] += 1; ekn.append(len(g)); ekd += [x - t for x in g]; ekw.append(lt - t)
        src = sorted((x['timestamp'], x['targetID'], x['abilityGameID']) for x in e['dmg'] if x['abilityGameID'] not in (388867,)); stt = [s[0] for s in src]
        for x in ab(e, 'dmg', 388867):
            i = bisect.bisect_left(stt, x['timestamp'] - 30); c = {s[2] for s in src[i:bisect.bisect_right(stt, x['timestamp'] + 5)] if s[1] == x['targetID']}
            for a in c or {'none in the fetched spells'}: ektr[a] += 1
    if 1262329 in T:
        for t in cast[1263438]: h = [x for x in ab(e, 'dmg', 1262765) if 0 <= x['timestamp'] - t <= 3000]; etc[len(h), len({x['targetID'] for x in h})] += 1; sp2 = sorted(x['timestamp'] for x in h)
    if 1262017 in T:
        for t in cast[121253]:
            g = [x for x in ab(e, 'dmg', 1262159) if 0 <= x['timestamp'] - t <= 5000]
            if g: fotf[len(g)] += 1; fper += [(x['timestamp'] - t) for x in g]; fdur[max(C.Counter(x['targetID'] for x in g).values())] += 1
print('charges gained at a swing', gain.most_common(12)); print(dict(per), 'ms between strikes', q(sp), 'ms from Keg Smash to the first', q(lag))
print('strikes in the 1.6 s after a Breath of Fire with no Keg Smash near', sorted(wall.items(), key=str))
print('Exploding Keg: enemies struck', dict(ek), 'burns 388867 a cast', q(ekn), 'ms after the cast', q(ekd), 'landing ms', q(ekw)); print('spells at the burn', ektr.most_common(14))
print('Empty the Cellar: (hits, targets)', etc.most_common(12)); print('Fuel on the Fire: hits a Keg Smash', sorted(fotf.items()), 'most on one enemy', dict(fdur), 'ms after it', q(fper))
for k, v in coef.items(): print(k, len(v), 'hit over attack power x versatility', q(v))
