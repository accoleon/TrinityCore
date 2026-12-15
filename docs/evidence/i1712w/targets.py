#!/usr/bin/env python3
"""Our raid damage done by target per window of a pull: targets.py SQLITE ENC T0 T1 [STEP]"""
import sys, json, sqlite3, collections
db, enc, a, b = sys.argv[1], int(sys.argv[2]), float(sys.argv[3]), float(sys.argv[4])
step = float(sys.argv[5]) if len(sys.argv) > 5 else 5
c = sqlite3.connect('file:%s?mode=ro' % db, uri=True)
opened, ended = c.execute('select opened_ms, ended_ms from encounter where id=?', (enc,)).fetchone()
players = {g for (g,) in c.execute('select guid from encounter_player where encounter=?', (enc,))}
w = collections.defaultdict(collections.Counter)
for g, t, p in c.execute("select guid,t,payload from event where feature='damage' and type='done' and t between ? and ?", (opened + a * 1000, opened + b * 1000)):
    if g not in players: continue
    q = json.loads(p)
    w[int(((t - opened) / 1000 - a) // step)][q.get('target')] += q.get('amount', 0)
for i in range(int((b - a) / step)):
    tot = sum(w[i].values())
    print('%5.0f-%-5.0f %6d k/s  %s' % (a + i * step, a + (i + 1) * step, tot / step / 1000,
        ', '.join('%s %d k/s' % (n, v / step / 1000) for n, v in w[i].most_common())))
