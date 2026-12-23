"""Table of `.prey points` output, one row per point, with the points that fail marked.

usage: points_table.py <points.txt> [<points-after.txt>]
A point fails when fewer than 15 of 100 tries pass, when it lies in water, or when its height is more than 3 yd off the
ground under it (the ground from 5 yd above it; a point with no ground there is measured against the top surface).
"""
import re
import sys

LINE = re.compile(r'zone (\d+) difficulty (\d+) rows (\d+) quest (\d+) at (\S+) (\S+) (\S+) ground (\S+) top (\S+) water (\d) indoors (\d) pass (\d+) of \d+, '
                  r'refused: no ground (\d+) water (\d+) slope (\d+) no path (\d+) long path (\d+)')
HEAD = 'zone diff rows quest x y z ground top water indoors pass noground r_water slope nopath longpath verdict'.split()


def read(path):
    rows = []
    for line in open(path):
        m = LINE.search(line)
        if m:
            g = list(m.groups())
            z, ground, top = float(g[6]), g[7], g[8]
            stand = ground if ground != 'none' else top
            why = []
            if int(g[11]) < 15:
                why.append('tries')
            if g[9] == '1':
                why.append('water')
            if stand == 'none' or abs(float(stand) - z) > 3:
                why.append('height')
            rows.append(g + [','.join(why) or 'ok'])
    return rows


rows = read(sys.argv[1])
print('\t'.join(HEAD))
for r in rows:
    print('\t'.join(r))
print(f'points {len(rows)} bad {sum(r[-1] != "ok" for r in rows)}', file=sys.stderr)
