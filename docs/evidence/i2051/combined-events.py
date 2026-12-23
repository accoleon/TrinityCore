#!/usr/bin/env python3
"""Rows of the combined wave (combined.stage). Usage: combined-events.py <bots-events.sqlite>"""
import json, sqlite3, sys, time

db = sqlite3.connect(f'file:{sys.argv[1]}?mode=ro', uri=True)
rows = list(db.execute("select t, name, feature, type, payload from event join bot using(guid) order by t, event.id"))
keep = ('step', 'quest', 'objective', 'object', 'entry', 'guid', 'from', 'to', 'kind', 'result', 'reason', 'killer_entry',
        'target_hp', 'guide', 'step_order', 'budget_ms')
for name in ('Duelg', 'Duelh', 'Dueli', 'Sxanna', 'Sxberta', 'Catchaa', 'Catchba'):
    print(f'## {name}')
    for t, n, f, y, p in rows:
        j = json.loads(p)
        if n != name:
            continue
        duel = name.startswith('Duel') and j.get('entry') in (187187, 187189) and y in ('gossip', 'engage', 'talk')
        credit = y == 'objective' and j.get('objective') in (423893, 445483)
        state = y in ('turned_in', 'accepted', 'objectives_done', 'given_up', 'failed', 'died', 'fast_forward', 'dropped',
                      'resumed', 'staged', 'goal_set', 'goal_applied', 'logout') or (f == 'step' and j.get('kind') == 'wait_respawn')
        if duel or credit or state:
            print(time.strftime('%T', time.localtime(t / 1000)), f'{f}.{y}', json.dumps({k: j[k] for k in keep if k in j}))
