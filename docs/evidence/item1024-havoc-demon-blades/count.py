import sqlite3, json, sys, collections
F = sys.argv[3] if len(sys.argv) > 3 else "/logs/bots-events.sqlite"
db = sqlite3.connect("file:%s?mode=ro" % F, uri=True)
since = int(sys.argv[1]) if len(sys.argv) > 1 else 0
lvl = int(sys.argv[2]) if len(sys.argv) > 2 else 0
rows = db.execute("select id,t,level,type,payload from event where guid=45 and subsystem='Combat' and level>=? and t>=?", (lvl, since)).fetchall()
print("rows", len(rows))
c = collections.Counter()
for id_, t, l, ty, p in rows:
    p = json.loads(p)
    if ty == "fight_end": c[("fight_end", l, p["result"])] += 1
    elif ty == "cast": c[("cast", l, p.get("what"), p.get("spell"))] += 1
    elif ty == "cast_refused": c[("refused", l, p.get("spell"), p.get("result"))] += 1
    elif ty == "spellhit" and p.get("caster_guid") == 45 and p.get("victim") == "Webwood Spider" and p.get("amount", 0) > 0:
        c[("hit", l, p["spell"])] += 1
for k, v in sorted(c.items(), key=str): print(k, v)
