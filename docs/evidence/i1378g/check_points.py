"""Checks every crystal point of prey_hunt_target on the server's own terrain, one bot per zone in parallel.

usage: check_points.py <slice> <out.tsv> <zone1 bot> <zone2 bot> <zone3 bot> <zone4 bot>
Per point, the bot is teleported onto it and the console answers:
  ground  `.bots floors`: the surface nearest the point's height is within 5 yd of it and has headroom
  water   `.bots liquidscan` radius 0: the point is not in or under liquid
  area    `.bots position` (the bot's own area) lies in the zone's area by the AreaTable parent chain
  path    `.bots navpath` from the point to a spot 40 yd away on one of 8 bearings gives a complete path (type 1)
A failed point is searched at its own x, y on the nearest surface, then in rings of 5 to 20 yd, for the first spot that
passes all four. Points already in an earlier run's log given as a seventh argument are not checked again.
"""
import math, os, re, subprocess, sys, time
from concurrent.futures import ThreadPoolExecutor

ROOT = '/home/accoleon/wowmidnight/'
SLICE, OUT, BOTS = sys.argv[1], sys.argv[2], sys.argv[3:7]


def run(*args):
    r = subprocess.run(list(args), capture_output=True, text=True, cwd=ROOT)
    return r.stdout + r.stderr


def console(line):
    return run('tools/observe/observe', SLICE, 'console', line)


def rows(sql):
    lines = run('tools/observe/observe', SLICE, 'db', '--database', 'world', sql).strip().splitlines()
    return [l.split('\t') for l in lines[1:]]


area_parents = {}


def in_area(area, zone_area):
    while area:
        if area == zone_area:
            return True
        if area not in area_parents:
            m = re.search(r'ParentAreaID\s+(\d+)', run('dev-tools/wowdb2/bin/wowdb2', 'get', 'AreaTable', '--id', str(area)))
            area_parents[area] = int(m[1]) if m else 0
        area = area_parents[area]
    return False


def teleport(bot, m, x, y, z):
    console(f'bots teleport {bot} {x:.1f} {y:.1f} {z + 0.5:.1f} {m}')
    for _ in range(5):
        time.sleep(0.5)
        out = console(f'bots position {bot}')
        p = re.search(r'online at \((\S+), (\S+), (\S+)\) map (\d+)', out)
        if p and int(p[4]) == m and math.hypot(float(p[1]) - x, float(p[2]) - y) < 6:
            time.sleep(1)
            return console(f'bots position {bot}')
    return out


def surfaces(bot, m, x, y):
    out = console(f'bots floors {m} {x:.1f} {y:.1f} {bot}')
    return [(float(z), int(h)) for z, h in re.findall(r'z (\S+) gap_above \S+ headroom (\d)', out)]


def check(bot, m, x, y, z, zone_area, quick=False):
    """(failed checks, ground z, bot area, passing bearing)"""
    pos = teleport(bot, m, x, y, z)
    failed = []
    found = surfaces(bot, m, x, y)
    ground = min(found, key=lambda s: abs(s[0] - z), default=None)
    if not ground or abs(ground[0] - z) > 5 or not ground[1]:
        failed.append('ground')
    gz = ground[0] if ground else z
    wet = console(f'bots liquidscan {bot} {x:.1f} {y:.1f} {gz + 1:.1f} 0 1')
    status = re.search(r'status 0x([0-9A-F]+)', wet)
    if status and int(status[1], 16) & 0xC:
        failed.append('water')
    a = re.search(r'bot area (\d+)', pos)
    area = int(a[1]) if a else 0
    if not in_area(area, zone_area):
        failed.append('area')
    bearing = None
    if quick and failed:
        return failed, gz, area, bearing
    no_mesh = False
    for k in range(8):
        rx, ry = x + 40 * math.cos(k * math.pi / 4), y + 40 * math.sin(k * math.pi / 4)
        ring = surfaces(bot, m, rx, ry)
        for rz, _ in sorted(ring, key=lambda s: abs(s[0] - gz))[:2]:
            out = console(f'bots navpath {bot} {rx:.1f} {ry:.1f} {rz:.1f}')
            start = re.search(r'navpath map \d+ \((\S+?),(\S+?),(\S+?)\)', out)
            gen = re.search(r'gen : type=(\d+)', out)
            if start and gen and gen[1] == '1' and math.dist((float(start[1]), float(start[2]), float(start[3])), (x, y, gz)) < 7:
                bearing = k * 45
                break
            # no navmesh polygon under the start: no bearing can pass
            if ' sp=0/3402823' in out:
                no_mesh = True
                break
        if no_mesh or bearing is not None:
            break
    if bearing is None:
        failed.append('path')
    return failed, gz, area, bearing


def correct(bot, m, x, y, z, zone_area):
    for r in (0, 5, 10, 15, 20):
        for k in range(8 if r else 1):
            cx, cy = x + r * math.cos(k * math.pi / 4), y + r * math.sin(k * math.pi / 4)
            found = surfaces(bot, m, cx, cy)
            if not found:
                continue
            cz = min(found, key=lambda s: abs(s[0] - z))[0]
            wet = re.search(r'status 0x([0-9A-F]+)', console(f'bots liquidscan {bot} {cx:.1f} {cy:.1f} {cz + 1:.1f} 0 1'))
            if wet and int(wet[1], 16) & 0xC:
                continue
            if not check(bot, m, cx, cy, cz, zone_area, quick=True)[0]:
                return f'{cx:.0f} {cy:.0f} {cz:.1f}'
    return 'none'


done_before = {}
if len(sys.argv) > 7:
    for l in open(sys.argv[7]):
        m = re.match(r'\d\d:\d\d:\d\d (\d\t\d+\t.*)', l.rstrip('\n'))
        if m:
            done_before[tuple(m[1].split('\t')[:2])] = m[1]


zones = {int(z): (int(m), int(a)) for z, m, a in rows('SELECT Zone, MapID, AreaID FROM prey_hunt_zone')}
points = rows('SELECT Zone, QuestID, CrystalX, CrystalY, CrystalZ FROM prey_hunt_target WHERE Difficulty=1 ORDER BY Zone, QuestID')


def zone_run(zone):
    bot, (m, zone_area), done = BOTS[zone - 1], zones[zone], []
    for _, quest, x, y, z in (p for p in points if int(p[0]) == zone):
        if (str(zone), quest) in done_before:
            done.append(done_before[(str(zone), quest)])
            continue
        x, y, z = float(x), float(y), float(z)
        console(f'revive {bot}')
        failed, gz, area, bearing = check(bot, m, x, y, z, zone_area)
        if failed:
            print('searching', zone, quest, failed, gz, area, flush=True)
        fix = ('pending' if os.environ.get('NO_FIX') else correct(bot, m, x, y, z, zone_area)) if failed else ''
        line = f'{zone}\t{quest}\t{x:.0f} {y:.0f} {z:.0f}\t{gz:.2f}\t{area}\t{bearing}\t{",".join(failed) or "ok"}\t{fix}'
        print(time.strftime('%H:%M:%S'), line, flush=True)
        done.append(line)
    return done


with ThreadPoolExecutor(4) as pool:
    result = [l for d in pool.map(zone_run, range(1, 5)) for l in d]
with open(OUT, 'w') as f:
    f.write('zone\tquest\tpoint\tground_z\tarea\tbearing\tresult\tcorrected_estimate\n' + '\n'.join(result) + '\n')
print('points', len(result), 'failed', sum('\tok\t' not in l for l in result))
