#!/usr/bin/env python3
"""Capacity of the soak rule: 6 or 12 Rotten Mushrooms a channel, each at a spot within 3 yd of a random member, five members on a ring round
the boss, the tank first by the branch's rule, each soak a walk at 7 yd/s with 1.5 s to react; the time each mushroom waits.  usage: mushroom_capacity.py"""
import math, random
random.seed(1)
def run(per_tick, dead=0):
    place = [(0, 4)] + [(math.cos(a) * r, math.sin(a) * r) for a, r in ((0.5, 5), (2.0, 5), (3.5, 5), (5.0, 22))]; pos = place[:5 - dead] if dead else place[:]
    free = [0.0] * len(pos); stacks = [[] for _ in pos]; wait = []; most = [0] * len(pos)
    for tick in range(1, 7):
        for _ in range(per_tick):
            t = 1.1 * tick; c = random.choice(pos); a = random.random() * 2 * math.pi; r = 3 * math.sqrt(random.random()); m = (c[0] + r * math.cos(a), c[1] + r * math.sin(a))
            def key(i):
                s = sum(1 for e in stacks[i] if e > max(t, free[i])); d = math.dist(pos[i], m)
                return (max(t, free[i]), 0 if i == 0 and d <= 12 and s <= 1 else 1, s, d)
            i = min(range(len(pos)), key=key); at = max(t, free[i]) + 1.5 + max(0, math.dist(pos[i], m) - 2) / 7
            pos[i] = m; free[i] = at; stacks[i].append(at + 3.7); most[i] += 1; wait.append(at - t)
    return wait, max(most)
for per, what in ((1, "one a tick"), (2, "two a tick (after the Mushroom Pile)")):
    for dead in (0, 1, 2):
        w, m = [], []
        for _ in range(5000): a, b = run(per, dead); w += a; m.append(b)
        w.sort(); print(f"{what}, {5 - dead} alive: a mushroom waits median {w[len(w) // 2]:.1f} s, 99% {w[int(.99 * len(w))]:.1f} s, longest {w[-1]:.1f} s; burst (12 s) {sum(x > 12 for x in w)} of {len(w)}; most by one member {sum(m) / len(m):.1f}")
