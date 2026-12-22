"""near_hit.py DB RUN: every bellow a Feral took in neither Bear Form nor a defensive (hit before absorbs over 1000k): its last 2.5 s."""
import json, sqlite3, sys
c = sqlite3.connect(f"file:{sys.argv[1]}?mode=ro", uri=True); run = int(sys.argv[2]); n = 0; tot = 0
for g, name in c.execute("select guid,name from bot where name like 'Tufl%'").fetchall():
    for t, p in c.execute("select t,payload from event where run_id=? and guid=? and type='taken' and (payload like '%\"spell\":1235125,%' or payload like '%\"spell\":1234681,%') and payload like '%\"kind\":\"spell\"%'", (run, g)).fetchall():
        d = json.loads(p); tot += 1
        if d["original"] < 1036000 and d["hp"]: continue
        ev = []
        for tt, ty, q in c.execute("select t,type,payload from event where run_id=? and guid=? and t between ? and ? and type in('cast_verified','cast_unverified','order','walk','hazard','leg','aura') order by t,id", (run, g, t - 2500, t + 400)):
            q = json.loads(q)
            if ty == "aura" and q["spell"] not in (5487, 768, 22812, 61336): continue
            if ty == "order" and q.get("state") not in ("fired", "issued"): continue
            ev.append(f"{(tt - t) / 1000:+.2f} {ty} {q.get('kind') or q.get('what') or ''} {q.get('spell', '')} {q.get('state') or q.get('reason') or ''}")
        n += 1; print(name, "hit", round(d["original"] / 1e3), "hp after", round(d["hp"] / 1e3), "/", round(d["max_hp"] / 1e3), "| " + "; ".join(ev))
print("bellows on Ferals", tot, "listed", n)
