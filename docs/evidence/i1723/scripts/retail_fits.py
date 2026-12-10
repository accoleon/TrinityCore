#!/usr/bin/env python3
"""Retail raid finder facts behind the Nek'zali script changes, from cached Warcraft Logs event pages (no query):
Soul Transfer 1295085 hits against the distance to the Echo's point, Hungering Pyre 1289855 unmitigated total per cast, and the
stuns that land on the Echoes of Jawae and on the Restless Amani.
Usage: python3 -I retail_fits.py RAWDIR   (RAWDIR: stacks/evidence-archive-2026-12-09/docs/evidence/i1385/run24-nekzali/wcl-raw)"""
import collections, glob, json, math, os, statistics, sys

WELL, ECHO_N, ECHO_S = (204.9, 0.1), (206.8, 49.2), (207.0, -49.3)
STUNS = {408, 1833, 853, 132168, 46968, 119381, 179057, 30283, 132169, 5211, 118905, 20549, 255723, 221562, 1287663, 31935, 105421, 31661}
fights = collections.defaultdict(dict)
for p in glob.glob(os.path.join(sys.argv[1], '*.json')):
    try:
        ev = json.load(open(p))['data']['reportData']['report']['events']['data']
    except Exception:
        continue
    for e in ev:
        fights[(os.path.basename(p)[:6], e.get('fight'))][(e['timestamp'], e.get('type'), e.get('sourceID'), e.get('targetID'), e.get('abilityGameID'), e.get('hitType'))] = e
pos = lambda e: (e['y'] / 100, -e['x'] / 100)

def seg(p, a, b):
    dx, dy = b[0] - a[0], b[1] - a[1]
    t = max(0.0, min(1.0, ((p[0] - a[0]) * dx + (p[1] - a[1]) * dy) / (dx * dx + dy * dy)))
    return math.hypot(p[0] - a[0] - t * dx, p[1] - a[1] - t * dy)

hit, miss, pyre, stun_echo, stun_amani = [], [], [], [], collections.Counter(), collections.Counter()
for d in fights.values():
    ev = sorted(d.values(), key=lambda e: e['timestamp'])
    st = [e for e in ev if e.get('abilityGameID') == 1295085 and e['type'] == 'damage']
    groups = []
    for e in st:
        (groups[-1].append(e) if groups and e['timestamp'] - groups[-1][0]['timestamp'] < 1000 else groups.append([e]))
    for g in groups:
        hp = [pos(e) for e in g if e.get('x') is not None]
        if not hp:
            continue
        echo = ECHO_N if sum(p[1] for p in hp) > 0 else ECHO_S
        t, hits = g[0]['timestamp'], {e['targetID'] for e in g}
        near = {e['targetID']: pos(e) for e in ev if abs(e['timestamp'] - t) < 800 and e.get('x') is not None and e.get('resourceActor') == 2 and e['type'] == 'damage'}
        for a, p in near.items():
            (hit if a in hits else miss).append(round(seg(p, WELL, echo), 1))
    py = collections.defaultdict(list)
    for e in ev:
        if e.get('abilityGameID') == 1289855 and e['type'] == 'damage':
            py[e['timestamp'] // 2000].append(e.get('unmitigatedAmount', 0))
    pyre += [(len(v), sum(v)) for v in py.values()]
    echoes = {e['sourceID'] for e in ev if e.get('abilityGameID') in (1295085, 1289855, 1294933) and e['type'] == 'damage'}
    amani = {e['sourceID'] for e in ev if e.get('abilityGameID') == 1294729}
    for e in ev:
        if e['type'] == 'applydebuff' and e.get('abilityGameID') in STUNS:
            if e.get('targetID') in echoes:
                stun_echo[e['abilityGameID']] += 1
            elif e.get('targetID') in amani:
                stun_amani[e['abilityGameID']] += 1
hit.sort(); miss.sort()
print(f"Soul Transfer: {len(hit)} hits, distance to the well-Echo segment max {max(hit)} yd; misses nearest {miss[:8]}")
print("Hungering Pyre per cast (soakers, unmitigated total):", sorted(set(pyre)))
print("stuns applied on Echoes of Jawae:", dict(stun_echo), "on Restless Amani:", dict(stun_amani))
