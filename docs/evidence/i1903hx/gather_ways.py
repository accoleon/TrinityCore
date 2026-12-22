"""gather_ways.py BUILDER: the legs of the +24 first gather offline (bound 11: route pulls 1-4 with Striker 11000500, the stand's own pack last) by the pull walk's
rules: a way round with margin 2, then 1, ending where the creature notices the puller, else in the taunt's range (28 yd, once per 8 s); none: the first creature
on the cheapest way is drawn before the leg (own pack) or taken along (bound 11). The start of a leg is where the one before ended. Capacity is not asked."""
import sys
from ways import *
START = (4349.8, -4951.1, 104.9)
LEGS = [[11000520, 11000500], [11000522, 11000506, 11000527], [11000513, 11000510], [11000473, 11000485]]
def run(name, legs, start, bound=11):
    print(f"\n== {name}"); legs = [list(l) for l in legs]; at = start; fighting = []; taunt = -99.0; t = 0.0
    n = 0
    while legs and n < 20:
        n += 1; leg = legs[0]; own = {g for l in legs for g in l} | set(fighting); goal = pos(min(leg, key=lambda g: math.dist(pos(g), at)))
        near = {g for g in own if any(math.dist(pos(g), pos(o)) <= AGGRO + 2 for o in leg)}
        th = threats(at, goal, [g for g in static if g not in fighting and g not in leg and g not in near and pull_of.get(g, 99) >= 0])
        ready = t + math.dist(at, goal) / 7 >= taunt + 8
        tries = [(m, r) for m in (2, 1) for r in ((AGGRO - 1, 28) if ready else (AGGRO - 1,))]
        R = ask([line("new", r, m, 0.75, 0, at, goal, th) for m, r in tries] + [line("new", AGGRO - 1, 1, 0, 6, at, goal, th)])
        hit = next(((tries[i], r) for i, r in enumerate(R[:-1]) if r["found"]), None)
        if hit:
            (m, r), w = hit; t += w["yd"] / 9; at = w["way"][-1] if w["way"] else at
            if r == 28: taunt = t
            print(f"{t:5.1f} s  {', '.join(map(name_, leg))}: {w['yd']:.0f} yd, margin {m}, ends {r:.0f} yd short at ({at[0]:.0f},{at[1]:.0f}); searches {sum(x['us'] for x in R[:tries.index((m, r)) + 1])} us"); fighting += leg; legs.pop(0); continue
        th_ = [th[i] for i in R[-1]["through"]]; print(f"{t:5.1f} s  {', '.join(map(name_, leg))}: closed by {', '.join(map(name, th_)) or 'the floor'}; {sum(x['us'] for x in R)} us")
        if not th_: legs.pop(0); continue
        first = th_[0]; k = next((i for i, l in enumerate(legs) if first in l), None)
        if k is not None: legs.insert(0, legs.pop(k)); print("        drawn first"); continue
        pack = sorted(comes([first]) - own); total = len(own) + len(pack)
        if total <= bound: legs.insert(0, pack); print("        taken along:", ", ".join(map(name, pack)))
        else: legs.append(legs.pop(0)); print("        not taken along: bound"); n += 5
    print("left out:", legs or "nobody", "| fighting", len(fighting))
name_ = lambda g: str(g)[-3:]
if __name__ == "__main__":
    globals()["name_"] = lambda g: str(g)[-3:]
    run("first gather in the order of the plan", LEGS, START)
    run("first gather, pull 1 first", [LEGS[2], LEGS[3], LEGS[0], LEGS[1]], START)
