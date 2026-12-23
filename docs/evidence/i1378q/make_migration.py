"""Merges the search results into one table, checks each new point's zone and writes the migration.

usage: make_migration.py <slice> <migration.sql> <found.tsv>...   (a later file replaces an earlier point)
"""
import re
import subprocess
import sys

ROOT = '/home/accoleon/wowmidnight/'
SLICE, SQL = sys.argv[1:3]
MAPS = {1: 0, 2: 0, 3: 2694, 4: 2771}
AREAS = {1: 15968, 2: 15947, 3: 15355, 4: 16648}
BOTS = {0: 'Auditeast', 2694: 'Audithar', 2771: 'Voidmage'}


def run(*args):
    return subprocess.run(args, capture_output=True, text=True, cwd=ROOT).stdout


def chain(area):
    seen = []
    while area:
        seen.append(area)
        m = re.search(r'ParentAreaID\s+(\d+)', run('dev-tools/wowdb2/bin/wowdb2', 'get', 'AreaTable', '--id', str(area)))
        area = int(m[1]) if m else 0
    return seen


points = {}
for path in sys.argv[3:]:
    for line in open(path).read().splitlines()[1:]:
        f = line.split('\t')
        key = (int(f[0]), int(f[1]), int(f[2]))
        if f[4] != 'none':
            points[key] = f[3:]
        else:
            points.setdefault(key, f[3:])

statements = []
print('zone\tdiff\tquest\told\tx\ty\tz\tdistance\tindoors\tpass\tarea\tin_zone')
for (zone, difficulty, quest), (old, x, y, z, distance, indoors, passed) in sorted(points.items()):
    out = run('tools/observe/observe', SLICE, 'console', f'bots floors {MAPS[zone]} {x} {y} {BOTS[MAPS[zone]]}')
    floors = [(abs(float(h) - float(z)), int(a)) for h, a in re.findall(r'z (\S+) gap_above \S+ headroom \d \| area (\d+)', out)]
    area = min(floors)[1] if floors else 0
    print(f'{zone}\t{difficulty}\t{quest}\t{old}\t{x}\t{y}\t{z}\t{distance}\t{indoors}\t{passed}\t{area}\t{int(AREAS[zone] in chain(area))}')
    # a Hard or Nightmare point is shared by the thirty targets of its zone
    where = f'`QuestID`={quest} AND `Zone`={zone}' if difficulty == 1 else f'`Zone`={zone} AND `Difficulty`={difficulty}'
    statements.append(f'UPDATE `prey_hunt_target` SET `CrystalX`={x},`CrystalY`={y},`CrystalZ`={z} WHERE {where};')

with open(SQL, 'w') as f:
    f.write('-- Prey hunts: crystal points where the placement test of traps and Coalescing Anguish finds too little room\n'
            '-- (fewer than 15 of 100 tries in an audit run, water, or a height off the ground). Each moves to the nearest open place found on the\n'
            '-- surface around it where at least 40 of 100 tries pass. All new places are estimates.\n' + '\n'.join(statements) + '\n')
