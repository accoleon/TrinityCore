"""Does the merged offering choice (BotOfferingOrders::Pick) walk into Spirit of Hunger 11000593 in any state of the offerings?

usage: (cd ../i1903dt && python3 ../i1903ff/spirit_states.py)
`gather`: with that guide line, the states in which BotGateRules::GathersPack hands the uses left to the gather of the carried pack are not the
puller's to choose (the way to no spawn left is clear, and the carried pack stands at as many as are wanted). Every subset of the other seven offerings already used, the puller at each used offering or at a stand of route pulls 10-12, the route's pulls 1-12
dead and the creatures at a used offering dead (`cleared`) or alive. The choice: the lowest cost of the creatures whose reach R the straight way enters
(health x what the party loses to it), then the nearest. Rule `merged` (i1903dt): twice off the route or in a carried pull. Rule `new`: the same,
and a spawn a creature off the route stands at (its reach R less the 5 yd margin covers it) after every other. `guide`: 11000553, 11000558 and 11000566 at Barrel 11000479 are in route pull 13. Spawns and route: ../i1903dt/*.tsv. `fights` counts the
choices that wake 11000593: at the pool, or on the way to another spawn."""
import collections, itertools, math, os, sys
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '../i1903dt'))
from comp import sp, route
from proj import RT, RO, HP
OFF = {k: sp[11000000 + k][1:3] for k in (492, 469, 458, 478, 453, 498, 479, 480)}
CR = {k: v for k, v in sp.items() if v[0] in HP}; PATROL = {11000565}; SP = 11000593
carried = {i for l in route.values() for i, b in l if b}; onr = {i for n, l in route.items() for i, _ in l}
DEAD = {i for n, l in route.items() if n <= 12 for i, _ in l} | PATROL
STANDS = [(4155, -5077), (4142, -5072), (4130, -5124), (4144, -5129), (4164, -5155), (4195, -5063)]
def woken(a, b, dead, R):
    dx, dy = b[0] - a[0], b[1] - a[1]; L = dx * dx + dy * dy; out = []
    for i, (e, x, y, *_) in CR.items():
        if i in dead: continue
        t = max(0, min(1, ((x - a[0]) * dx + (y - a[1]) * dy) / L)) if L else 0
        if math.hypot(a[0] + t * dx - x, a[1] + t * dy - y) <= R: out.append(i)
    return out
G = {11000553, 11000558, 11000566}
def weight(i, rule, guide):
    e = CR[i][0]; w = HP[e] / 1e6 * (RT[e] * .35 + RO[e]) / 1e3; on = i in onr or guide and i in G; car = i in carried or guide and i in G
    return w * (2 if car or not on else 1)
def guarded(k, rule, guide, dead, R): return rule == 'new' and any(i not in dead and i not in onr and not (guide and i in G) and math.dist(CR[i][1:3], OFF[k]) <= max(13, R - 5) for i in CR)
beside = {k: {i for i in CR if math.dist(CR[i][1:3], OFF[k]) <= 13} for k in OFF}
for (rule, guide), R in itertools.product((('merged', 0), ('new', 0), ('new', 1), ('new', 2)), (13, 16, 18.5, 23.5, 26)):
    n = handed = 0; pool = collections.Counter(); way = collections.Counter(); first = {}
    for r in range(0, 6):
        for used in itertools.combinations([k for k in OFF if k != 498], r):
            for cleared in (True, False):
                dead = DEAD | (set().union(*[beside[k] for k in used]) if cleared and used else set())
                for at in [OFF[k] for k in used] + STANDS:
                    n += 1; left = [k for k in OFF if k not in used]
                    if guide == 2:
                        wake = {k: {i for i in CR if i not in dead and math.dist(CR[i][1:3], OFF[k]) <= max(13, R - 5)} for k in left}
                        if all(woken(at, OFF[k], dead, R) for k in left) and sum(any(i in carried or i in G for i in w) for w in wake.values()) >= 6 - r: handed += 1; continue
                    key = {k: (guarded(k, rule, guide, dead, R), round(sum(weight(i, rule, guide) for i in woken(at, OFF[k], dead, R))), math.dist(at, OFF[k])) for k in left}
                    k = min(left, key=key.get)
                    if SP in woken(at, OFF[k], dead, R):
                        (pool if k == 498 else way)[(r, k)] += 1
                        first.setdefault((r, k), (used, at, {q: v[1] for q, v in key.items()}))
    print(f'## {rule}{("", ", guide", ", guide, gather")[guide]}, reach {R} yd: {n} states, {handed} to the gather; picks the pool {sum(pool.values())}, wakes the Spirit on the way to another spawn {sum(way.values())}')
    for c, what in ((pool, 'pool'), (way, 'way')):
        for k, v in sorted(c.items()): print(f'   {what}: {k[0]} used, picks 11000{k[1]}: {v} states, e.g. used {first[k][0]} from {tuple(round(q) for q in first[k][1])}, costs {first[k][2]}')
