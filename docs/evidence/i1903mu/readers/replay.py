"""Replay the changed decisions over the recorded keys: replay.py PKDIR (the per-party pickles of docs/evidence/i1903mj/readers/mj.py)."""
import collections as C
import math
import pathlib
import sys

sys.dont_write_bytecode = True
sys.path.insert(0, str(pathlib.Path(__file__).resolve().parents[2] / 'i1903mj' / 'readers'))
import mj  # noqa: E402

ORDER = ('controller', 'order')
HIT = ('damage', 'taken')
wall = C.Counter()
strafe = C.Counter()
apart = C.Counter()
walls = C.Counter()
for party in mj.load(sys.argv[1]):
    roles = party['mem']
    events = party['ev']
    hits = C.defaultdict(list)
    for e in events:
        if e[2:4] == HIT:
            hits[e[1]].append((e[0], e[4]))
    escaping = {}
    last_wall = {}
    replay_wall = {}
    cycles = {}
    for e in events:
        t, who, kind, name, d = e[0], e[1], e[2], e[3], e[4]
        role = roles.get(who)
        if (kind, name) == ORDER and d.get('kind') == 'defensive' and role == 'Elemental':
            if d['spell'] == 108271 and d['state'] == 'landed':
                last_wall[who] = t
            if d['spell'] == 51490 and d['state'] == 'issued':
                ready = t - last_wall.get(who, -999) >= 90 and t - replay_wall.get(who, -999) >= 90
                near = [h for at, h in hits[who] if -0.1 < at - t < (d.get('land_in_ms') or 0) / 1000 + 1]
                low = min([100 * h['hp'] / h['max_hp'] for h in near if h.get('max_hp')] or [100])
                end = 'killed' if any(h.get('killed') for h in near) else 'low <35%' if low < 35 else 'low <60%' if low < 60 else 'above 60%'
                wall['Thunderstorm ordered, Astral Shift ' + ('ready' if ready else 'not ready') + ', ' + end] += 1
                if ready:
                    replay_wall[who] = t
                    walls[party['s']] += 1
        if kind == 'avoid' and name == 'hazard':
            escaping[who] = t if d.get('what') == 'ground' else None if d.get('what') == 'clear' else escaping.get(who)
        if (kind, name) == ('spacing', 'posture') and d.get('what') == 'strafe_for_cast':
            since = t - escaping[who] if escaping.get(who) else None
            strafe['strafe during an escape' if since is not None and since < 3 else 'strafe otherwise'] += 1
        if (kind, name) == ('shelter', 'target') and d.get('result') == 'picked':
            cycles.setdefault(d['cycle'], {})[role] = d
    for picked in cycles.values():
        tank = picked.get('Blood') or picked.get('Brewmaster')
        healer = picked.get('Holy') or picked.get('Restoration')
        if tank and healer and tank.get('spot_x') is not None and healer.get('spot_x') is not None:
            yd = math.hypot(tank['spot_x'] - healer['spot_x'], tank['spot_y'] - healer['spot_y'])
            apart['tank and healer more than 30 yd apart' if yd > 30 else 'together'] += 1
for title, table in (('Elemental orders', wall), ('Astral Shifts the change adds, per key', walls), ('Strafes', strafe), ('Squall shelters', apart)):
    print(title)
    for key, n in sorted(table.items()):
        print(f'  {n:5d}  {key}')
