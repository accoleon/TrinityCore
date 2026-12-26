"""The second gather of each key: when the patrolling Spirit of Hunger 11000565 joined and by which spell, the puller's trail waits, the party's damage
from second 90 to the end of the gather, and the server's stalls in it. gather.py EVENTS.sqlite [EVENTS.sqlite...]"""
import json, sqlite3, statistics, sys
LO, HI = 90, 240
for db in sys.argv[1:]:
    c = sqlite3.connect(f"file:{db}?mode=ro", uri=True)
    rows = []
    for k, inst, st in c.execute("select id,instance_id,started_ms from keystone_run order by id").fetchall():
        lab, = c.execute("select substr(name,-2) from keystone_member where keystone_run=? limit 1", (k,)).fetchone()
        w = c.execute("select u.id,cc.begin_ms,cc.begin_x,cc.begin_y from creature_combat cc join unit u on u.id=cc.unit where cc.instance_id=? and u.entry=245855"
                      " and cc.begin_x between 4140 and 4215 and cc.begin_y between -5160 and -5060 and cc.begin_ms between ? and ? order by 2 limit 1",
                      (inst, st + 60000, st + HI * 1000)).fetchone()
        by = None
        if w:
            by = c.execute("select m.name,d.spell,d.kind,(d.t-?)/1000.0 from damage_done d left join keystone_member m on m.guid=d.guid and m.keystone_run=? where d.target=? and m.guid is not null order by d.t limit 1", (st, k, w[0])).fetchone()
        dmg, = c.execute("select sum(d.amount) from damage_done d join unit u on u.id=d.target where d.guid in (select guid from keystone_member where keystone_run=?)"
                         " and d.t between ? and ?", (k, st + LO * 1000, st + 170000)).fetchone()
        waits = [(round((t - st) / 1000, 1), json.loads(p)["result"][11:] or "begins", json.loads(p)["struck_spawn"]) for t, p in c.execute(
            "select t,payload from event_row where instance_id=? and type='chain' and payload like '%trail_wait%' and t between ? and ? order by t", (inst, st + LO * 1000, st + HI * 1000))]
        rows.append((lab, bool(w), dmg or 0))
        print(lab, "joined", w and round((w[1] - st) / 1000, 1), w and tuple(map(int, w[2:])), by, "damage 90-170 s %.0fM" % ((dmg or 0) / 1e6), "waits", waits)
    print(db, "keys", len(rows), "joined", sum(r[1] for r in rows), "median damage %.0fM" % (statistics.median(r[2] for r in rows) / 1e6))
