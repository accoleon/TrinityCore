#!/usr/bin/env python3
"""unseen.py DB RUN: presses of short own defensives a key (Feint 1966, Prismatic Barrier 235450, Fade 586), and of every hit of 40 % and more on their bot how many
fell while it stood."""
import collections, sqlite3, sys
db = sqlite3.connect(f'file:{sys.argv[1]}?mode=ro', uri=True); run = int(sys.argv[2])
for spec, spell, lasts in ((261, 1966, 6), (62, 235450, 60), (257, 586, 10)):
    pr = up = n = keys = 0; src = collections.Counter()
    for kid, inst, start in db.execute('select id,instance_id,started_ms from keystone_run where run_id=?', (run,)).fetchall():
        for g, in db.execute('select guid from keystone_member where keystone_run=? and spec=?', (kid, spec)).fetchall():
            keys += 1
            ev = db.execute('select t,what from member_aura where run_id=? and guid=? and spell=? and t>=? order by t', (run, g, spell, start)).fetchall()
            pr += sum(w == 0 for t, w in ev)
            for t, s, name in db.execute('select t,spell,(select name from unit where id=source) from damage_taken where run_id=? and guid=? and t>=? and 100*(health_removed+absorbed)>=40*max_hp', (run, g, start)):
                n += 1; last = [w for et, w in ev if et <= t]
                on = bool(last) and last[-1] != 2; up += on
                if not on: src[(name, s)] += 1
    print(spec, spell, 'keys', keys, 'presses a key', round(pr / max(1, keys), 1), 'heavy hits', n, 'under it', up, 'not under it', src.most_common(6))
