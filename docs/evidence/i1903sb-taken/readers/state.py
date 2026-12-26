"""state.py DB: every key of the last wave now: its age, its first pull, the creatures of its first gather still in the fight, its deaths."""
import sqlite3, sys, time
d = sqlite3.connect(f'file:{sys.argv[1]}?mode=ro', uri=True)
rn = d.execute('select max(run_id) from keystone_run').fetchone()[0]
for k, i, rt, st in d.execute('select id,instance_id,route,started_ms from keystone_run where run_id=?', (rn,)).fetchall():
    cc = d.execute('select begin_ms,end_ms from creature_combat where run_id=? and instance_id=? and begin_ms<?', (rn, i, st + 60000)).fetchall()
    dead = d.execute("select (t-?)/1000 from event_row where run_id=? and instance_id=? and feature='death' and type='died' order by t", (st, rn, i)).fetchall()
    print(k, i, rt, 'age', round(time.time() - st / 1000), 'first pull', cc and round((min(b for b, _ in cc) - st) / 1000, 1), 'open', sum(e is None for _, e in cc), 'of', len(cc),
        'last dead at', max((round((e - st) / 1000) for _, e in cc if e), default=0), 'deaths', [x[0] for x in dead])
