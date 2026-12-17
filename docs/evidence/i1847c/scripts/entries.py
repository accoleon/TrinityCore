import sqlite3, sys, json, collections
con = sqlite3.connect(f"file:{sys.argv[1]}?mode=ro", uri=True)
tot = collections.Counter(); totd = collections.Counter()
for eid in [int(x) for x in sys.argv[2].split(",")]:
    o, = con.execute("select opened_ms from encounter where id=?", (eid,)).fetchone()
    guids = [g for g, in con.execute("select guid from encounter_player where encounter=?", (eid,))]
    q = ",".join(map(str, guids))
    apps = con.execute(f"select guid, t, x, y from event where feature='aura' and type='aura' or (feature='metrics' and type='aura') and guid in ({q}) and t between ? and ? and json_extract(payload,'$.spell')=1309471 and json_extract(payload,'$.what')='apply'", (o+168400, o+200000)).fetchall()
    apps = [a for a in apps if a[0] in guids]
    c = collections.Counter()
    for g,t,x,y in apps:
        r = con.execute("select feature, type, payload from event where guid=? and t between ? and ? and ((feature='avoid') or (feature='encounter' and type in ('front_detour','walk','stand','move')) or (feature='spacing')) order by t desc limit 1", (g, t-1500, t)).fetchone()
        if r:
            p = json.loads(r[2]); k = f"{r[0]}.{r[1]}:{p.get('what') or p.get('kind') or p.get('why')}"
        else: k = "none"
        c[k]+=1
    dmg = con.execute(f"select count(*) from event where feature='damage' and type='taken' and guid in ({q}) and t between ? and ? and json_extract(payload,'$.spell')=1309471 and json_extract(payload,'$.damage')>0", (o+168300, o+200000)).fetchone()[0]
    cross = con.execute(f"select count(*) from event where feature='avoid' and guid in ({q}) and t between ? and ? and json_extract(payload,'$.what')='cross'", (o+160000, o+200000)).fetchone()[0]
    print(f"enc {eid}: entries {len(apps)} real ticks {dmg} cross rows {cross}: {c.most_common(8)}")
