"""outcome.py NAME=FILE.pkl ...: the first pulls of each side at The Hoardmonger (a pull under 60 s is one without its keystone, left out): kills; deaths by cause; spores 1234846 carried into the throws 1234734 of Spoiled Supplies and into
the bellows, ticks there, by role; steps by role; bursts; what stands at each bellow; the tank's health; damage a second. Causes: bellow = within 8 s of its hit, throw = by a throw or within 3 s of one (with spores: one ticked in the
6 s before), cone = Bonespike Slam 1235129 or its ground, cut to the named spells of the last 3 s. Counts of eight pulls, not rates."""
import pickle, sys, collections as C, statistics as st
ROLES = ('Tank', 'Healer', 'Arms', 'Outlaw', 'Feral'); TH, SP, BU = 1234734, 1234846, 1245593; BEL = (1234681, 1235125); med = lambda v: st.median(v) if v else float('nan')
for a in sys.argv[1:]:
    name, f = a.split('='); P = [p for p in pickle.load(open(f, 'rb')) if p['nth'] == 1 and p['dur'] > 60]; D = C.Counter(); L = []
    for p in P:
        for x, s in sorted(p['died']):
            e = [e for e in p['taken'] if e[1] == s and x - 6 < e[0] <= x + .1]; b = max((v for v in p['bel'] if v <= x + .2), default=-99); w = 'with spores' if any(q[2] == SP for q in e) else 'without'
            c = f'bellow, {w}' if x - b <= 8 else f'throw, {w}' if any(q[2] == TH and q[0] > x - 3 for q in e) else 'cone' if any(q[2] in (1235129, 1235405, 1234021) and q[0] > x - 3 for q in e) else 'other'
            D[c] += 1; L.append(f"{p['party']} {s} {x:.0f} s {c}" + ('' if c != 'other' else f" {sorted({q[2] for q in e if q[0] > x - 2 and q[4] > .03})}"))
    N = len(P); T = sum(p['dur'] for p in P)
    print(f"\n== {name}: {N} pulls, {sum(p['res'] == 'kill' for p in P)} kills, {sum(len(p['died']) for p in P)} deaths; durations {sorted(round(p['dur']) for p in P)}\n  deaths by cause: " + ', '.join(f'{k} {v}' for k, v in sorted(D.items())) + '\n    ' + '; '.join(L))
    for w, t0, t1 in (('throws (first throw to 3 s after the last)', -17.4, -9.9), ('bellow (hit to 8 s after)', 0, 8)):
        for lab, ok in (('bellows 2-5', lambda n: 2 <= n <= 5), ('bellows 6 and later', lambda n: n >= 6)):
            G = C.defaultdict(list)
            for p in P:
                for b in p['bel']:
                    n = round((b - 9) / 40.1) + 1
                    if not ok(n): continue
                    for s in p['M']:
                        if any(m == s and x < b + t0 for x, m in p['died']): continue
                        k = [e for e in p['taken'] if e[1] == s and e[2] == SP and b + t0 < e[0] <= b + t1]; h = [v for x, v in p['hp'][s] if b + t0 - .1 <= x <= b + t1]; at0 = any(e[1] <= b + t0 < (e[2] or e[1] + 12) for e in p['spores'] if e[0] == s)
                        G[s].append((len(k), sum(e[4] for e in k), min(h, default=1), at0, any(m == s and b + t0 - .1 <= x <= b + t1 for x, m in p['died'])))
            V = [v for s in ROLES for v in G[s]]
            print(f"  {w}, {lab}: " + ' | '.join(f"{s} {sum(v[0] > 0 for v in G[s])}/{len(G[s])} ticked on, {st.mean(v[1] for v in G[s]) if G[s] else 0:.2f} health, lowest {med([v[2] for v in G[s]]):.2f}" for s in ROLES) + f" || spores standing at its start {sum(v[3] for v in V)}/{len(V)}, dead {sum(v[4] for v in V)}")
    M = [m for p in P for m in p['mush'].values()]; S = {s: [m['at'] - m['grown'] for m in M if m['by'] == s and m['at']] for s in ROLES}; tot = sum(map(len, S.values()))
    print(f"  mushrooms {len(M)}, bursts {sum(len(p['bursts']) for p in P)} (with four or five alive {sum(sum(1 for m, x in {(m, min(x for x, q in p['died'] if q == m)) for _, m in p['died']} if x < t) <= 1 for p in P for t in p['bursts'])}); steps: " + ', '.join(f"{s} {len(v)} ({len(v) / tot:.0%}, {med(v):.1f} s after it grew)" for s, v in S.items()))
    E = C.defaultdict(list); W = C.defaultdict(list)
    for p in P:
        for e in p['spores']: E[e[0]].append(e[3]); (W[e[0]].append(e[2] - e[1]) if e[3] == 'dispel' and e[2] else None)
    print('  spores removed by a cure: ' + ', '.join(f"{s} {E[s].count('dispel')} of {len(E[s])}, after {med(W[s]):.1f} s" for s in ROLES))
    raid = lambda p, b: [r for t, _, r in p['raid'] if r != 'Ascendance' and b - 9 <= t <= b + 1.5]
    print('  raid cooldowns at the bellows: ' + ', '.join(f"{n}: {sum(bool(raid(p, b)) for p in P for b in p['bel'] if round((b - 9) / 40.1) + 1 == n)} of {sum(round((b - 9) / 40.1) + 1 == n for p in P for b in p['bel'])}" for n in range(1, 9)) + f"; cast at no bellow {sum(not any(b - 9 <= t <= b + 1.5 for b in p['bel']) for p in P for t, _, r in p['raid'] if r != 'Ascendance')}")
    tank = [h for p in P for x, h in p['hp']['Tank'] if 0 < x < p['dur']]
    print(f"  tank health: median {med(tank):.2f}, readings under 0.35 {sum(h < .35 for h in tank) / len(tank):.1%}; lowest a pull {[round(min(h for x, h in p['hp']['Tank'] if 0 < x < min([p['dur']] + [q for q, m in p['died'] if m == 'Tank'])), 2) for p in P]}")
    print(f"  cone 1235129 hits: on the tank {sum(e[2] == 1235129 and e[1] == 'Tank' for p in P for e in p['taken'])}, on others {sum(e[2] == 1235129 and e[1] != 'Tank' for p in P for e in p['taken'])}; ground 1235405 ticks on others {sum(e[2] == 1235405 and e[1] != 'Tank' for p in P for e in p['taken'])}")
    print(f"  damage a second, whole pull: median {med([sum(d[2] for d in p['dmg'] if 0 <= d[0] <= p['dur']) / p['dur'] for p in P]) / 1e3:.0f}k; first 120 s {med([sum(d[2] for d in p['dmg'] if 0 <= d[0] < 120) / 120 for p in P]) / 1e3:.0f}k, by member " + ', '.join(f"{s} {med([sum(d[2] for d in p['dmg'] if d[1] == s and 0 <= d[0] < 120) / 120 for p in P]) / 1e3:.0f}k" for s in ROLES))
