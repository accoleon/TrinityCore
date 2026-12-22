"""Shuffle 215479 of each party's Brewmaster: share of its seconds in combat with the aura up, and how often it lapsed.  usage: shuffle_up.py STORE:RUN:LETTER ..."""
import sqlite3, json, sys, statistics as st
for a in sys.argv[1:]:
    f, run, w = a.rsplit(':', 2); db = sqlite3.connect('file:%s?mode=ro' % f, uri=True); out = []
    for g, n in db.execute("select guid, name from bot where name like ? order by name", ('Viadok%s_' % w,)).fetchall():
        sec = {t // 1000 for t, in db.execute("select t from event where run_id=? and guid=? and subsystem='Combat' and feature='damage' and type in ('done','taken')", (int(run), g))}
        up = set(); on = None; drops = 0
        for t, p in db.execute("select t, payload from event where run_id=? and guid=? and feature='metrics' and type='aura' and payload like '%\"spell\":215479,%' order by t", (int(run), g)):
            k = json.loads(p)['what']
            if k == 'apply' and on is None: on = t
            elif k in ('remove', 'expire', 'removed') and on is not None: up |= set(range(on // 1000, t // 1000 + 1)); on = None; drops += (t // 1000) in sec
        if on is not None and sec: up |= set(range(on // 1000, max(sec) + 1))
        if sec: out.append((round(len(sec & up) / len(sec), 3), drops))
    print(a.split('/')[-1], 'share of combat seconds, lapses in combat', out, 'median', st.median(x for x, _ in out), st.median(d for _, d in out))
