"""Casts a minute by the enemies the party hits each second, reference and ours, each cast counted once.
casts_n.py refs.pkl ours.pkl LEVEL [LAST_SECOND]"""
import pickle, sys, json, collections as C
R = pickle.load(open(sys.argv[1], 'rb')); K = pickle.load(open(sys.argv[2], 'rb')); lv = int(sys.argv[3]); last = float(sys.argv[4]) if len(sys.argv) > 4 else 900
B = [(1, 2), (3, 5), (6, 9), (10, 40)]
bk = lambda n: next((b for b in B if b[0] <= n <= b[1]), None)
name = {}
for r in R.values(): name.update({a: n for _, _, a, n, *_ in r['casts']})
name.update({5308: 'Execute', 280735: 'Execute', 281000: 'Execute', 13877: 'Blade Flurry', 446035: 'Bladestorm', 106839: 'Skull Bash', 1261867: 'Heart of the Wild', 2908: 'Soothe', 5938: 'Shiv', 119381: 'Leg Sweep', 6552: 'Pummel', 1766: 'Kick', 116705: 'Spear Hand Strike', 441591: 'Ravage', 441776: 'Coup de Grace', 445332: 'Demolish'})
def rate(rows, dmg, who, sec):
    # rows (t, player, name); dmg (t, player, target)
    hit = C.defaultdict(set); act = C.defaultdict(set)
    for t, p, k in dmg: hit[int(t)].add(k); act[p].add(int(t))
    out = {}
    for p, s in who.items():
        S = C.Counter(); live = {x + d for x in act[p] for d in (-1, 0, 1)}
        for x in live:
            b = bk(len(hit.get(x, ())))
            if b: S[b] += 1
        N = C.defaultdict(C.Counter)
        for t, q, n in rows:
            if q == p and int(t) in live:
                b = bk(len(hit.get(int(t), ())))
                if b: N[b][n] += 1
        out.setdefault(s, []).append((S, N))
    return out
def merge(L):
    T = C.defaultdict(lambda: (C.Counter(), C.defaultdict(C.Counter)))
    for o in L:
        for s, v in o.items():
            for S, N in v:
                T[s][0].update(S)
                for b, c in N.items(): T[s][1][b].update(c)
    return T
ref = merge(rate([(t, p, n) for t, p, a, n, *_ in r['casts']], [(t, p, k) for t, p, a, k, *_ in r['damage']], {p: i['spec'].split('-')[-1] for p, i in r['players'].items()}, 0) for r in R.values())
r24 = merge(rate([(t, p, n) for t, p, a, n, *_ in r['casts']], [(t, p, k) for t, p, a, k, *_ in r['damage']], {p: i['spec'].split('-')[-1] for p, i in r['players'].items()}, 0) for r in R.values() if r['level'] == 24)
def ours(k):
    W = k['rows']; rows = []; seen = {}
    for f in ('rotation.cast_verified', 'rotation.cast_unverified', 'cooldown.cast'):
        for t, g, d in W.get(f, []):
            if t < last: rows.append((t, g, name.get(d['spell'], str(d['spell']))))
    ver = C.defaultdict(list)
    for f in ('rotation.cast_verified', 'rotation.cast_unverified'):
        for t, g, d in W.get(f, []): ver[g, name.get(d['spell'], str(d['spell']))].append(t)
    # a cooldown row and its verified row are one cast
    rows = [(t, g, n) for t, g, n in rows if (t, g, n) in {(a, g, n) for a in ver[g, n]} or not any(abs(t - a) < 5 for a in ver[g, n])]
    rows.sort(); u = []
    for t, g, n in rows:
        if t - seen.get((g, n), -9) < .3: continue
        seen[g, n] = t; u.append((t, g, n))
    return rate(u, [(t, g, d['target_guid']) for t, g, d in W['damage.done'] if d['target_entry'] and t < last], k['members'], 0)
our = merge(ours(k) for k in K.values() if k['level'] == lv)
for s in ('Arms', 'Feral', 'Outlaw', 'Brewmaster'):
    print('==', s, 'seconds: +24 reference', [r24[s][0][b] for b in B], 'references +20 to +25', [ref[s][0][b] for b in B], 'ours +%d' % lv, [our[s][0][b] for b in B])
    al = C.Counter()
    for T in (r24, our):
        for b in B:
            for n, v in T[s][1][b].items(): al[n] += v / max(1, T[s][0][b])
    print('   %-26s' % 'casts a minute at' + ''.join('%22s' % ('%d-%d enemies' % b) for b in B) + '   (+24 reference / all / ours)')
    OFF = {'Pummel', 'Kick', 'Skull Bash', 'Spear Hand Strike', 'Gift of the Ox', 'Sprint', "Tiger's Fury", 'Barkskin', 'Avatar', 'Charge', 'Spell Reflection', 'Die by the Sword', 'Evasion', 'Cloak of Shadows', 'Feint', 'Adrenaline Rush',
           'Survival Instincts', 'Purifying Brew', 'Celestial Infusion', 'Black Ox Brew', 'Provoke', 'Fortifying Brew', 'Heroic Leap', 'Battle Stance', 'Defensive Stance', 'Frenzied Regeneration', "Voracious Heart of Ula'tek", 'Snowdrift', 'Rallying Cry', 'Heart of the Wild', 'Sweeping Strikes', 'Preparation', 'Tricks of the Trade', "Tiger's Lust", 'Harpoon', 'Prowl', 'Incarnation: Avatar of Ashamane'}
    print('   %-26s' % 'on the global cooldown' + ''.join('%22s' % ' / '.join('%.1f' % (60 * sum(v for n, v in T[s][1][b].items() if n not in OFF) / max(1, T[s][0][b])) for T in (r24, ref, our)) for b in B))
    for n, _ in al.most_common(24):
        q = lambda T, b: '%.1f' % (60 * T[s][1][b][n] / T[s][0][b]) if T[s][0][b] >= 20 else '-'
        print('   %-26s' % str(n)[:26] + ''.join('%22s' % (q(r24, b) + ' / ' + q(ref, b) + ' / ' + q(our, b)) for b in B))
