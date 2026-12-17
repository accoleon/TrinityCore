import sqlite3, sys, json, collections
con = sqlite3.connect(f"file:{sys.argv[1]}?mode=ro", uri=True)
for eid in [int(x) for x in sys.argv[2].split(",")]:
    o, = con.execute("select opened_ms from encounter where id=?", (eid,)).fetchone()
    guids = [g for g, in con.execute("select guid from encounter_player where encounter=?", (eid,))]
    print(f"== enc {eid}")
    for g in guids:
        ticks = con.execute("select t, x, y from event where guid=? and feature='damage' and type='taken' and t between ? and ? and json_extract(payload,'$.spell')=1309471 and json_extract(payload,'$.damage')>0 order by t", (g, o+168300, o+200000)).fetchall()
        if not ticks: continue
        name = con.execute("select json_extract(payload,'$.name') from event where guid=? and json_extract(payload,'$.name') is not null limit 1", (g,)).fetchone()
        lines = []
        for t,x,y in ticks:
            r = con.execute("select t, feature, type, payload from event where guid=? and t between ? and ? and ((feature='avoid') or (feature='encounter') or (feature='spacing')) order by t desc limit 3", (g, t-2000, t)).fetchall()
            desc = "; ".join(f"{(rt-o)/1000:.1f} {f}.{ty}:{json.loads(p).get('what') or json.loads(p).get('kind') or json.loads(p).get('why')}" for rt,f,ty,p in r)
            lines.append(f"   tick {(t-o)/1000:.1f} ({x:.0f},{y:.0f})  <- {desc}")
        print(f" guid {g}: {len(ticks)} ticks"); print("\n".join(lines))
