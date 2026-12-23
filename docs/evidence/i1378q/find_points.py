"""Finds for every bad row of a points table the nearest surface place that the placement test accepts.

usage: find_points.py <slice> <points.tsv> <out.tsv> <map0 bot> <map2694 bot> <map2771 bot>
Rings of growing radius around the point's x, y; on each spot every surface `.bots floors` lists is audited with
`.prey point`. A place is accepted when 40 or more of 100 tries pass, it is dry and the ground is at its height.
Of the first ring with an accepted place, an outdoor one with the most passing tries is taken.
"""
import math
import re
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor

ROOT = '/home/accoleon/wowmidnight/'
SLICE, TABLE, OUT = sys.argv[1:4]
MAP_BOT = {0: sys.argv[4], 2694: sys.argv[5], 2771: sys.argv[6]}
ZONE_MAP = {1: 0, 2: 0, 3: 2694, 4: 2771}
RADII = (0, 4, 8, 12, 16, 20, 25, 30, 40, 50, 60, 75, 90, 110, 130, 160, 200)
ANSWER = re.compile(r'ground (\S+) top \S+ water (\d) indoors (\d) pass (\d+) of')


def console(line):
    r = subprocess.run([ROOT + 'tools/observe/observe', SLICE, 'console', line], capture_output=True, text=True, cwd=ROOT)
    return r.stdout + r.stderr


def audit(map_id, x, y):
    found = []
    for z in re.findall(r'^\s+z (\S+) gap_above \S+ headroom 1', console(f'bots floors {map_id} {x:.1f} {y:.1f} {MAP_BOT[map_id]}'), re.M):
        z = round(float(z), 1)
        m = ANSWER.search(console(f'prey point {map_id} {x:.1f} {y:.1f} {z}'))
        if m and m[1] != 'none' and abs(float(m[1]) - z) <= 3 and m[2] == '0' and int(m[4]) >= 40:
            found.append((int(m[3]), -int(m[4]), x, y, round(float(m[1]), 1), int(m[4])))
    return found


def search(row):
    zone, x, y = int(row[0]), float(row[4]), float(row[5])
    map_id = ZONE_MAP[zone]
    with ThreadPoolExecutor(8) as pool:
        for r in RADII:
            n = 1 if r == 0 else 8 if r <= 16 else 16
            spots = [(x + r * math.cos(k * 2 * math.pi / n), y + r * math.sin(k * 2 * math.pi / n)) for k in range(n)]
            found = [f for fs in pool.map(lambda s: audit(map_id, *s), spots) for f in fs]
            if found:
                indoors, _, fx, fy, fz, passed = min(found)
                return f'{zone}\t{row[1]}\t{row[3]}\t{row[4]} {row[5]} {row[6]}\t{fx:.1f}\t{fy:.1f}\t{fz:.1f}\t{r}\t{indoors}\t{passed}'
    return f'{zone}\t{row[1]}\t{row[3]}\t{row[4]} {row[5]} {row[6]}\tnone'


rows = [line.rstrip('\n').split('\t') for line in open(TABLE)][1:]
with open(OUT, 'w') as out:
    out.write('zone\tdiff\tquest\told\tx\ty\tz\tradius\tindoors\tpass\n')
    for row in rows:
        if row[-1] != 'ok':
            line = search(row)
            print(line, flush=True)
            out.write(line + '\n')
            out.flush()
