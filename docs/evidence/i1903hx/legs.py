"""legs.py BUILDER: of the ways `Round` finds (ways.cpp, MODE legs), how many legs the pathfinder does not walk as searched.
The second gather's walk from where two parties started it (wave 2, vd and vf) to Curious Yearling 11000530, and every route pull's way."""
import math, sys
from ways import *
def show(title, s, g, th):
    for m in (2, 1):
        for reach in (15.5, 28.0):
            r = ask([line("legs", reach, m, 0.75, 0, s, g, th)])[0]
            print(f"{title:28} +{m} to {reach:4.0f} yd:", f"{r['yd']:4.0f} yd, {len(r['way'])} legs, refused {r['legs'][0]}, search {r['us']} us" if r["found"] else "no way")
g = pos(11000530); own = comes(pulls[pull_of[11000530]]); waiting = [x for x in static if x not in own and pull_of.get(x, 99) > 8]
for t, s in (("vd 4313,-5103", (4313.19, -5103.43, 98.5)), ("vf 4286,-5065", (4286.22, -5065.25, 98.7)), ("vf 4280,-5069", (4279.89, -5069.23, 98.7))):
    show(t, s, g, threats(s, g, waiting))
prev = ENTRANCE
for p in sorted(pulls):
    own = comes(pulls[p]); w = [x for x in static if x not in own and pull_of.get(x, 99) > p]
    goal = pos(min(pulls[p], key=lambda x: math.dist(pos(x), prev))); show(f"pull {p}", prev, goal, threats(prev, goal, w)); prev = centre(pulls[p])
