"""What carrying route pull 22 into Sentinel of Winter 244100 instead of killing route pulls 23 and 25 is worth, by key level.

usage: python3 route22.py [samples]

Without 22 the route holds 768 forces and 23 and 25 are needed (729); with it (33) they are not (19 and 21): 761.
Cost of the carry: the way from route pull 21's stand over 22 to the boss, less the straight way, at 8.1 yards a second (20% longer with the pack behind the
tank). The pack dies to the cleave on the boss. Gain: i1903fl's simulation of route pulls 23-27 less that of 24, 26, 27 (levels.py's model)."""
import math, random, sys, levels as L
S = L.S; N = int(sys.argv[1]) if len(sys.argv) > 1 else 200
c = lambda n: tuple(sum(S.SP[i][k] for i in S.ROUTE[n]) / len(S.ROUTE[n]) for k in (1, 2)); d = lambda a, b: math.hypot(a[0] - b[0], a[1] - b[1])
BOSS = (4587.1, -5213.5); P21 = c(21); P22 = [S.SP[i] for i in (12195082, 12195080, 12195083, 12195081, 12195079)]; P22 = (sum(p[1] for p in P22) / 5, sum(p[2] for p in P22) / 5)
way = d(P21, P22) + d(P22, BOSS); cost = (d(P21, P22) + 1.2 * d(P22, BOSS) - d(P21, BOSS)) / 8.1
print(f'21 to 22 {d(P21, P22):.0f} yd, 22 to the boss {d(P22, BOSS):.0f} yd, 21 to the boss {d(P21, BOSS):.0f} yd: the carry costs {cost:.0f} s\n| level | tank load, share of 1.4657M health a second | route pulls 23-27, s | 24, 26, 27, s | gain less the carry, s (10-90%) |\n|---|---|---|---|---|')
for level in range(19, 26):
    a, b = [], []
    for i in range(N):
        L.scale(level, 8.1, 'fi'); rnd = random.Random(f'1903-{i}'); m = {k: rnd.choice(v) for k, v in S.DEC.items()}; m['d1'] *= 1e3; m['cap'] *= 1e3; m['heal'] = L.HEALS[i % 3] * 1e3
        a.append(S.play(m, range(23, 28), (4528, -4906), 1, 1, 1, None)[0]); b.append(S.play(m, (24, 26, 27), (4528, -4906), 1, 1, 1, None)[0])
    g = [x - y - cost for x, y in zip(a, b)]
    print(f'| +{level} | {(203537 + 2 * 95172 + 3 * 72013) * L.F(level) / L.HPM:.2f} | {L.q(a, .5):.0f} | {L.q(b, .5):.0f} | {L.q(g, .5):.0f} ({L.q(g, .1):.0f}-{L.q(g, .9):.0f}) |')
