#!/usr/bin/env python3
"""Sight holds per party from a bot event log: sight.py <bots-events.sqlite> <since_ms> [until_ms].

Per tank: each walk/pull gather hold whose why says "out of line of sight" (the hold's first row, then the
first `gathered` row after it ends it), the straggler's `Group.follow.stop` rows inside the hold, the
`lead.sight` eyes_meet=false rows, and every `regroup` gave_up row.
"""
import json
import sqlite3
import sys

db = sqlite3.connect(f"file:{sys.argv[1]}?mode=ro", uri=True)
since = int(sys.argv[2])
until = int(sys.argv[3]) if len(sys.argv) > 3 else 1 << 62
rows = db.execute(
    "select e.t, b.name, e.feature, e.type, e.x, e.y, e.z, e.payload from event e join bot b using(guid)"
    " where e.subsystem='Group' and e.t >= ? and e.t < ? and e.feature in ('lead','follow') order by e.t",
    (since, until)).fetchall()

tanks = sorted({r[1] for r in rows if r[2] == 'lead'})
for tank in tanks:
    group = None
    for r in rows:
        if r[1] == tank:
            group = json.loads(r[7]).get('group')
            break
    print(f"== {tank} ({group})")
    lead = [r for r in rows if r[1] == tank and r[2] == 'lead']
    blind = [r for r in lead if r[3] == 'sight' and json.loads(r[7]).get('eyes_meet') is False]
    print(f"  lead.sight eyes_meet=false rows: {len(blind)}")
    for r in blind:
        p = json.loads(r[7])
        print(f"    t={r[0]} member={p['member']} at ({p['x']:.2f},{p['y']:.2f},{p['z']:.2f}) tank ({p['tank_x']:.2f},{p['tank_y']:.2f},{p['tank_z']:.2f})")
    gave = [r for r in lead if r[3] == 'regroup' and json.loads(r[7]).get('result') == 'gave_up']
    print(f"  regroup gave_up rows: {len(gave)}")
    for r in gave:
        print(f"    t={r[0]} {r[7][:300]}")
    episodes = 0
    i = 0
    while i < len(lead):
        r = lead[i]
        p = json.loads(r[7])
        if r[3] == 'regroup' and p.get('result') == 'holding' and 'line of sight' in p.get('why', ''):
            episodes += 1
            start = r[0]
            straggler = p['why'].split("'")[1]
            end = None
            j = i + 1
            while j < len(lead):
                q = json.loads(lead[j][7])
                if lead[j][3] == 'regroup' and q.get('result') in ('gathered', 'gave_up'):
                    end = lead[j]
                    break
                j += 1
            dur = (end[0] - start) / 1000.0 if end else None
            how = json.loads(end[7]).get('result') if end else 'open'
            stops = [s for s in rows if s[1] == straggler and s[2] == 'follow' and s[3] == 'stop'
                     and start - 1000 <= s[0] <= (end[0] if end else until)]
            print(f"  hold t={start} straggler={straggler} hold={p.get('hold')} standing={p.get('straggler_standing')} "
                  f"ended={how} after {dur} s; straggler stop rows in it: {len(stops)}")
            for s in stops:
                sp = json.loads(s[7])
                print(f"    stop t={s[0]} (+{(s[0] - start) / 1000.0:.2f} s) phase={sp.get('phase')} from={sp.get('from')} "
                      f"last_fail={sp.get('last_fail')} anchor_los={sp.get('anchor_los')} at ({s[4]:.2f},{s[5]:.2f},{s[6]:.2f})")
            i = j if end else len(lead)
        i += 1
    print(f"  sight holds: {episodes}")
