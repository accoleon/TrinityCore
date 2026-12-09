# Raid Finder Nek'zali kills: the Restless Amani rise points (first Gravebound Advance), the Echo of Jawae points, and
# the well-hit radius around the boss's spawn point, in game coordinates (game X = WCL y / 100, game Y = -WCL x / 100).
import sys, os, collections, math
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from wcl import q
from wcl_nekzali import FQ, events
from wcl_nekzali_all import KILLS
pts = collections.Counter(); echo = collections.Counter(); wells = []
for code, fid in KILLS:
    rep = q(FQ, {'c': code})['data']['reportData']['report']
    f = next(x for x in rep['fights'] if x['id'] == fid)
    actors = {a['id']: a for a in rep['masterData']['actors']}
    who = lambda i: actors.get(i, {}).get('name', str(i))
    s0 = f['startTime']
    for e in events(code, fid, s0, f['endTime'], 'Casts', 'Enemies'):
        if e['abilityGameID'] == 1287533 and e.get('x') is not None:
            pts[(round(e['y'] / 100), round(-e['x'] / 100))] += 1
    for e in events(code, fid, s0, f['endTime'], 'Casts', 'Enemies'):
        if who(e.get('sourceID')) == 'Echo of Jawae' and e['abilityGameID'] == 1292248 and e.get('x') is not None:
            echo[(round(e['y'] / 100, 1), round(-e['x'] / 100, 1))] += 1
    for e in events(code, fid, s0, f['endTime'], 'DamageTaken', 'Friendlies'):
        if e['abilityGameID'] == 1290390 and e.get('resourceActor') == 2:
            wells.append((e['y'] / 100, -e['x'] / 100))
print('Amani rise points (game x, y): count', sorted(pts.items()))
print('Echo of Jawae Soul Transfer points (game x, y): count', sorted(echo.items()))
cx = sum(p[0] for p in wells) / len(wells); cy = sum(p[1] for p in wells) / len(wells)
d = sorted(math.hypot(p[0] - cx, p[1] - cy) for p in wells)
print(f'Soulcoil Well hits {len(wells)}: centre ({cx:.1f}, {cy:.1f}), distance from it min {d[0]:.1f} median {d[len(d)//2]:.1f} p95 {d[int(len(d)*0.95)]:.1f} max {d[-1]:.1f}')
