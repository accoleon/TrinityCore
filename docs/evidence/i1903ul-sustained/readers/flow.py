"""Flowing Elements 1300219 and its free spender 1300222 by key: buffs gained, free spenders gained; and Arms' Heroic Strike presses with Master of Warfare
1269391's share of seconds. flow.py DB..."""
import json, sqlite3, sys, statistics as st
for db in sys.argv[1:]:
    d = sqlite3.connect(f'file:{db}?mode=ro', uri=True); g = []; f = []; h = []
    for i, r, s, e in d.execute("select instance_id, run_id, started_ms, started_ms + coalesce(elapsed_ms, 2000000) from keystone_run where route='blood' and level=21").fetchall():
        m = [x[0] for x in d.execute('select distinct guid from member_sample where run_id=? and instance_id=?', (r, i))]; q = ','.join(map(str, m))
        n = lambda a, w: d.execute(f'select count(*) from member_aura where run_id=? and spell=? and what in ({w}) and guid in ({q}) and t between ? and ?', (r, a, s, e)).fetchone()[0]
        g.append(n(1300219, '0')); f.append(n(1300222, '0'))
    print(db.split('/')[-1], 'keys', len(g), 'Flowing Elements gained', sorted(g), 'free spenders gained', sorted(f), 'free spenders a gain, median', round(st.median(b / max(a, 1) for a, b in zip(g, f)), 2))
