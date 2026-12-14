#!/usr/bin/env python3
"""Per-ability raw healing (effective + overheal) and casts per minute of every Restoration Druid of a reference kill,
from the Warcraft Logs Healing and Casts tables filtered by the player's actor id.
usage: refabil.py REFJSON"""
import json, pathlib, sys
root = pathlib.Path('/home/accoleon/wowmidnight')
sys.path.insert(0, str(root / 'tools' / 'lib'))
import wcl as wcllib
ref = json.load(open(sys.argv[1]))
c = wcllib.Wcl(pathlib.Path.home() / 'wowmidnight-runtime/cache/warcraftlogs')
for p in ref['players']:
    if p['spec'] != 'Druid-Restoration':
        continue
    q = '{ reportData { report(code: "%s") { h: table(dataType: Healing, fightIDs: [%d], sourceID: %d) c: table(dataType: Casts, fightIDs: [%d], sourceID: %d) } } }' % (
        ref['report'], ref['fight'], p['actor_id'], ref['fight'], p['actor_id'])
    r = c.query(q)
    rep = (r.get('data') or r)['reportData']['report']
    h, ca = rep['h']['data'], rep['c']['data']
    dur = h['totalTime'] / 1000
    print(f"{ref['report']}#{ref['fight']} {p['name']} actor {p['actor_id']} fight {dur:.1f} s")
    casts = {e['guid']: e.get('total', 0) for e in ca['entries']}
    tot = 0
    print(f"  {'ability':28s} {'id':>8s} {'eff k/s':>8s} {'over k/s':>8s} {'raw k/s':>8s} {'oh%':>5s} {'hits':>5s} {'casts':>5s} {'cpm':>5s}")
    for e in sorted(h['entries'], key=lambda e: -(e['total'] + e.get('overheal', 0))):
        raw = e['total'] + e.get('overheal', 0); tot += raw
        n = casts.get(e['guid'], 0)
        print(f"  {e['name'][:28]:28s} {e['guid']:8d} {e['total']/dur/1e3:8.2f} {e.get('overheal',0)/dur/1e3:8.2f} {raw/dur/1e3:8.2f} {100*e.get('overheal',0)/max(raw,1):5.0f} {e.get('hitCount',0):5d} {n:5d} {n*60/dur:5.2f}")
    print(f"  raw total {tot/dur/1e3:.2f} k/s")
    print("  casts:", ', '.join(f"{e['name']} {e.get('total',0)} ({e.get('total',0)*60/dur:.2f}/min)" for e in sorted(ca['entries'], key=lambda e: -e.get('total', 0))))
