"""The party's damage in the second gather: on the creatures that began their fight in it, from the first of them struck to the last blow (up to second 240 of
the key), per second.
Creatures of all instances share their unit rows, so the blows are the party's own. gather_dps.py EVENTS.sqlite..."""
import sqlite3, statistics, sys
for db in sys.argv[1:]:
    c = sqlite3.connect(f"file:{db}?mode=ro", uri=True)
    rows = []
    for k, inst, st in c.execute("select id,instance_id,started_ms from keystone_run order by id").fetchall():
        lab, = c.execute("select substr(name,-2) from keystone_member where keystone_run=? limit 1", (k,)).fetchone()
        T = st + 240000
        q = """select d.t,d.amount from damage_done d where d.t between ? and ? and d.guid in (select guid from keystone_member where keystone_run=?) and d.target in (select unit from creature_combat where instance_id=?
               and begin_x between 4100 and 4240 and begin_y between -5210 and -5080 and begin_ms between ? and ?) order by d.t"""
        d = c.execute(q, (st + 60000, T, k, inst, st + 60000, T)).fetchall()
        if not d:
            print(lab, "no gather"); continue
        t0, t1 = d[0][0], d[-1][0]
        w = [a for t, a in d if t <= t0 + 75000]
        rows.append((sum(a for _, a in d) / (t1 - t0) * 1000 / 1e6, sum(w) / 1e6, (t0 - st) / 1000, (t1 - t0) / 1000))
        print(lab, "begins %.0f lasts %.0f s, %.2fM a second, first 75 s %.0fM" % (rows[-1][2], rows[-1][3], rows[-1][0], rows[-1][1]))
    print(db, len(rows), "median per second %.2fM, first 75 s %.0fM, begins %.0f, lasts %.0f" % tuple(statistics.median(r[i] for r in rows) for i in (0, 1, 2, 3)))
