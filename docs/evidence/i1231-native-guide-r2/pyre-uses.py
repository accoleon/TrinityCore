#!/usr/bin/env python3
"""Item 1231 run 2: Ethereal Pyre (nav link kind use) uses per instance: pyre-uses.py <sqlite> --since-ms T --max-instance N"""
import sqlite3, json, sys, collections
db = sqlite3.connect(f'file:{sys.argv[1]}?mode=ro', uri=True)
since = int(sys.argv[sys.argv.index('--since-ms') + 1]); maxi = int(sys.argv[sys.argv.index('--max-instance') + 1])
enters = collections.defaultdict(list)
for t, g, p in db.execute("select t,guid,payload from event where subsystem='Group' and feature='run' and type='enter' and t>=? order by t", (since,)):
    enters[g].append((t, json.loads(p)['instance_id']))
c = collections.defaultdict(collections.Counter)
for t, g, p in db.execute("select t,guid,payload from event where feature='navlink' and type='use' and t>=? order by t", (since,)):
    i = None
    for et, ii in enters[g]:
        if et <= t: i = ii
    d = json.loads(p)
    if i and i <= maxi: c[i][(d['link'], d['use_entry'])] += 1
for i in sorted(c): print(f"i{i}", dict(c[i]), 'uses', sum(c[i].values()))
