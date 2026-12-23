"""Finds for every bad row of a points table the nearest surface place that the placement test accepts.

usage: find_points.py <slice> <points.tsv> <out.tsv> [quest,quest,...]
Rings of growing radius around the point's x, y, one `.prey find` per ring. The accepted place nearest to the point
in three dimensions is taken, an outdoor one before an indoor one; the rings end once their radius exceeds that distance.
"""
import math
import re
import subprocess
import sys

ROOT = '/home/accoleon/wowmidnight/'
SLICE, TABLE, OUT = sys.argv[1:4]
ZONE_MAP = {1: 0, 2: 0, 3: 2694, 4: 2771}
SPACING = 20
RADII = (0, 4, 8, 12, 16, 20, 25, 30, 40, 50, 60, 75, 90, 110, 130, 160, 200, 250, 300, 350, 400, 500, 600, 700, 800, 900, 1000, 1100)
PLACE = re.compile(r'Prey found: (\S+) (\S+) (\S+) indoors (\d) pass (\d+)')


def console(line):
    r = subprocess.run([ROOT + 'tools/observe/observe', SLICE, 'console', line], capture_output=True, text=True, cwd=ROOT)
    return r.stdout + r.stderr


def search(row):
    zone = int(row[0])
    head = f'{zone}\t{row[1]}\t{row[3]}\t{row[4]} {row[5]} {row[6]}'
    old = [float(v) for v in row[4:7]]
    best = None
    for r in RADII:
        if best and r > best[0][1]:
            break
        # a ring has 16 spots per call; as many calls as keep the spots about SPACING apart
        calls = 1 if r <= 16 else math.ceil(2 * math.pi * r / (16 * SPACING))
        for call in range(calls):
            out = console(f'prey find {ZONE_MAP[zone]} {row[4]} {row[5]} {row[6]} {r} {call * 22.5 / calls:.2f}')
            if 'Prey find: radius' not in out:
                print('no answer', zone, row[3], r, out.strip()[-80:], flush=True)
            for x, y, z, indoors, passed in PLACE.findall(out):
                key = (int(indoors), math.dist(old, (float(x), float(y), float(z))))
                if not best or key < best[0]:
                    best = (key, f'{head}\t{x}\t{y}\t{z}\t{key[1]:.0f}\t{indoors}\t{passed}')
    print(best[1] if best else f'{head}\tnone', flush=True)
    return best[1] if best else f'{head}\tnone'


rows = [line.rstrip('\n').split('\t') for line in open(TABLE)][1:]
if len(sys.argv) > 4:
    rows = [row for row in rows if row[3] in sys.argv[4].split(',')]
with open(OUT, 'w') as out:
    out.write('zone\tdiff\tquest\told\tx\ty\tz\tdistance\tindoors\tpass\n')
    for row in rows:
        if row[-1] != 'ok':
            line = search(row)
            out.write(line + '\n')
            out.flush()
