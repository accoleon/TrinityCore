#!/usr/bin/env python3
"""ways.py: the recorded walks of run_id 5 as input of `way` (way.cpp: BotPullApproach::Round over the map's navmesh).
ways.py | STRETCH=2 ./way <mmaps dir> 2825 for a puller's way, STRETCH=4 for a member's (BotWayRules::FloorSearch)."""
import csv, math, os
HERE = os.path.dirname(os.path.abspath(__file__))
S = {int(r['guid']): (float(r['x']), float(r['y']), float(r['z'])) for r in csv.DictReader(open(HERE + '/../i1903ky/spawns.tsv'), delimiter='\t')}
LEFT = [11000579, 11000580, 11000585, 11000593, 11000518, 11000504, 11000545, 11000600, 11000601, 11000603, 11000508, 11000528, 11000527,
        11000506, 11000522, 11000540, 11000510, 11000513]
PULL9 = [11000551, 11000557, 11000567]
def walk(name, start, end, reach, box, steps, ids, radius):
    disks = []
    for i in ids:
        yd = math.dist(S[i][:2], start[:2])
        disks += [S[i][0], S[i][1], round(min(radius, max(0, yd - 0.1)), 2)]
    print(name, *start, *end, reach, box, steps, len(ids), *disks)
for box, steps in ((35, 2600), (45, 3400)):
    for name, start in (('pb', (4151.2, -5115, 96.5)), ('pd', (4145.1, -5107.8, 96.5)), ('na', (4135.6, -5120.2, 98.5)), ('qd', (4180.5, -5076.2, 92))):
        walk(f'{name}_to_pull9', start, S[PULL9[1]], 15.5, box, steps, LEFT, 16.5)
for name, start, end in (('pc_gate', (4161, -5098, 101), (4239.6, -5218.8, 109.3)), ('qa_gate', (4162, -5147, 100), (4239.6, -5218.8, 109.3)),
                         ('qb_member', (4229, -5125, 98), (4164.8, -5160.8, 99)), ('pc_member', (4252.2, -5092, 101), (4186.5, -5094.3, 95))):
    walk(name, start, end, 0, 80, 6000, LEFT + PULL9, 18.5)
