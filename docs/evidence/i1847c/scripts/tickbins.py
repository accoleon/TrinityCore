import sqlite3, sys, collections
con = sqlite3.connect(f"file:{sys.argv[1]}?mode=ro", uri=True)
for eid in [int(x) for x in sys.argv[2].split(",")]:
    o, = con.execute("select opened_ms from encounter where id=?", (eid,)).fetchone()
    guids = [g for g, in con.execute("select guid from encounter_player where encounter=?", (eid,))]
    q = ",".join(map(str, guids))
    rows = con.execute(f"select guid, t, x, y, json_extract(payload,'$.amount') from event where feature='damage' and type='taken' and guid in ({q}) and t between ? and ? and json_extract(payload,'$.spell')=1309471", (o+160000, o+200000)).fetchall()
    c = collections.Counter()
    xs = collections.Counter()
    for g,t,x,y,a in rows:
        s=(t-o)/1000
        b = "forming<168.3" if s<168.3 else "168.3-170" if s<170 else "170-174" if s<174 else "174-180" if s<180 else ">=180"
        c[b]+=1
    print(eid, len(rows), dict(sorted(c.items())), "bots", len({r[0] for r in rows}))
