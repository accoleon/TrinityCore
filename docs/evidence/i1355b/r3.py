#!/usr/bin/env python3
"""Regression reading: r3.py <bots-events.sqlite> <since_ms> <until_ms> <group,group,...> [<a_since> <a_until>].

(a) every follow.stop row with last_fail sight_here and the longest same-bot run of consecutive sight_here rows
(rows of that bot's follow.stop stream, in order) with its span; (b) via sight.py; (d) follow.stop rows per
follower-minute in the window (and in the A window when given).
"""
import json
import sqlite3
import sys

db = sqlite3.connect(f"file:{sys.argv[1]}?mode=ro", uri=True)
since, until = int(sys.argv[2]), int(sys.argv[3])
groups = sys.argv[4].split(',')


def stops(a, b, gs):
    q = ("select e.t, b.name, e.x, e.y, e.z, e.payload from event e join bot b using(guid) where e.feature='follow'"
         " and e.type='stop' and e.t between ? and ? order by e.t")
    return [r for r in db.execute(q, (a, b)) if not gs or json.loads(r[5]).get('group') in gs]


rows = stops(since, until, groups)
print(f"(a) sight_here rows in {since}..{until}:")
per = {}
for r in rows:
    per.setdefault(r[1], []).append(r)
    p = json.loads(r[5])
    if p.get('last_fail') == 'sight_here':
        print(f"  t={r[0]} {r[1]} phase={p.get('phase')} from={p.get('from')} anchor={p.get('anchor')} "
              f"anchor_yd={p.get('anchor_yd', 0):.2f} anchor_los={p.get('anchor_los')} at ({r[2]:.2f},{r[3]:.2f},{r[4]:.2f})")
best = (0, None, 0, 0)
for name, rs in per.items():
    n, first = 0, 0
    for r in rs:
        if json.loads(r[5]).get('last_fail') == 'sight_here':
            if n == 0:
                first = r[0]
            n += 1
            if n > best[0]:
                best = (n, name, first, r[0])
        else:
            n = 0
print(f"  longest consecutive sight_here run: {best[0]} rows ({best[1]}, {best[2]}..{best[3]}, "
      f"{(best[3] - best[2]) / 1000.0:.2f} s)")


def rate(a, b, gs):
    rs = stops(a, b, gs)
    bots = {r[1] for r in rs}
    minutes = (b - a) / 60000.0
    return len(rs), len(bots), minutes, len(rs) / max(1, len(bots)) / minutes


n, b, m, r = rate(since, until, groups)
print(f"(d) follow.stop rows: {n} over {b} followers x {m:.1f} min = {r:.2f} per follower-minute")
if len(sys.argv) > 6:
    n, b, m, r = rate(int(sys.argv[5]), int(sys.argv[6]), None)
    print(f"    run A window: {n} over {b} followers x {m:.1f} min = {r:.2f} per follower-minute")
