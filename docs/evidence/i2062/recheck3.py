#!/usr/bin/env python3
"""Rows of the Sx bots (recheck3.stage) on their staged quest: credits, talks, object use, loot, turn-in, failures.
Usage: recheck3.py <bots-events.sqlite>"""
import json, sqlite3, sys

BOTS = {'Sxanna': 79105, 'Sxberta': 79105, 'Sxcato': 27964, 'Sxdora': 27964, 'Sxelsa': 86737, 'Sxfrida': 86737}
db = sqlite3.connect(f'file:{sys.argv[1]}?mode=ro', uri=True)
rows = list(db.execute("select t, name, feature, type, payload from event join bot using(guid) where name like 'Sx%' order by t, event.id"))
start = {}
for t, n, f, y, p in rows:
    start.setdefault(n, t)
for name, quest in BOTS.items():
    print(f'## {name} {quest}')
    for t, n, f, y, p in rows:
        if n != name or t - start[name] > 720_000:
            continue
        j = json.loads(p)
        sec = (t - start[name]) // 1000
        if j.get('quest') == quest and (y in ('staged', 'turned_in', 'objectives_done', 'problem') or (f == 'step' and y in ('failed', 'bound'))
                or (y == 'objective' and (quest != 79105 or j['objective'] == 445483)) or j.get('kind') == 'gossip_hello_proxy'):
            keep = {k: j[k] for k in ('step', 'objective', 'object', 'entry', 'from', 'to', 'required', 'kind', 'result', 'reason', 'detail', 'then', 'budget_ms') if k in j}
            print(f'+{sec}s {f}.{y} {json.dumps(keep)}')
        elif (f, y) in (('interact', 'use'), ('loot', 'looted')) and j.get('entry') == 206573 or y == 'kept' and f == 'hold':
            print(f'+{sec}s {f}.{y} {json.dumps({k: j[k] for k in ("entry", "item", "result", "reason", "name") if k in j})}')
    banned = [(y, json.loads(p)) for t, n, f, y, p in rows if n == name and json.loads(p).get('quest') == quest
              and any(w in y + str(json.loads(p).get('kind')) for w in ('mechanic_skip', 'spawnless_objective', 'interacting'))]
    print(f'mechanic_skip/spawnless_objective/interacting rows: {len(banned)}')
