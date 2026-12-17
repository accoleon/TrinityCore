import sqlite3, sys, collections
con = sqlite3.connect(f"file:{sys.argv[1]}?mode=ro", uri=True)
T = collections.Counter(); B = collections.Counter()
for eid in [int(x) for x in sys.argv[2].split(",")]:
    o, = con.execute("select opened_ms from encounter where id=?", (eid,)).fetchone()
    guids = [g for g, in con.execute("select guid from encounter_player where encounter=?", (eid,))]
    c = collections.Counter(); b = collections.Counter()
    for g in guids:
        r = con.execute("select x,y from event where guid=? and t between ? and ? and x is not null order by t desc limit 1", (g, o+166000, o+168400)).fetchone()
        if not r: continue
        x = r[0]; k = "x>=680" if x >= 680 else "665-680" if x >= 665 else "650-665" if x >= 650 else "<650"
        n = con.execute("select count(*) from event where guid=? and feature='damage' and type='taken' and t between ? and ? and json_extract(payload,'$.spell')=1309471 and json_extract(payload,'$.damage')>0", (g, o+168300, o+200000)).fetchone()[0]
        c[k] += n; b[k] += 1
    print(eid, "ticks", dict(c), "bots", dict(b)); T.update(c); B.update(b)
print("all ticks", dict(T), "bots", dict(B))
