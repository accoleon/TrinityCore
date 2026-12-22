"""turned_back.py DB:RUN ...: members under a pull chain's wait order after the stand (another member's `stand` row gives the wait point): each time
a member that had come nearer the wait point is then 5 yd or more farther from it again, with the pool escapes left out (they lead a few yards).
Prints one line per gather: the member, seconds under the order after the stand, how often it was turned back, and the yards it lost."""
import json, math, sqlite3, sys
for spec in sys.argv[1:]:
    db, run = spec.rsplit(":", 1); c = sqlite3.connect(f"file:{db}?mode=ro", uri=True); n = lost = secs = 0; print("==", db.rsplit("/", 1)[-1], run)
    names = dict(c.execute("select guid, name from bot"))
    for t0, p in c.execute("select t, payload from event where run_id=? and type='chain' and json_extract(payload,'$.result')='stand' order by t", (run,)).fetchall():
        d = json.loads(p); party = d["instance_id"]
        for g, oid, p2 in c.execute("select guid, json_extract(payload,'$.order_id'), json_extract(payload,'$.age_ms') from event where run_id=? and type='order' and json_extract(payload,'$.kind')='pull_chain' and json_extract(payload,'$.step')='wait' and json_extract(payload,'$.state')='cancelled' and json_extract(payload,'$.party')=? and t between ? and ?", (run, party, t0, t0 + 45000)).fetchall():
            t1 = c.execute("select max(t) from event where run_id=? and guid=? and type='order' and json_extract(payload,'$.order_id')=? and json_extract(payload,'$.state')='cancelled'", (run, g, oid)).fetchone()[0]
            v = [(t, math.dist((x, y), (d["wait_x"], d["wait_y"]))) for t, x, y in c.execute("select t, x, y from event where run_id=? and guid=? and x is not null and t between ? and ? order by t, id", (run, g, t0, t1))]
            best, back, yd = 1e9, 0, 0.0; top = 0.0; down = False
            for t, q in v:
                if q < best: best = q; down = down and q > best; top = q
                if q > best + 5: down = True; top = max(top, q)
                elif down: down = False
                if down and q < top - 3: back += 1; yd += top - best; best = q; top = q; down = False
            if down: back += 1; yd += top - best
            if back:
                n += back; lost += yd; secs += (t1 - t0) / 1000
                print(f"  party {party} chain {d['chain']}: {names.get(g, g)} {(t1 - t0) / 1000:.0f} s under the wait order after the stand, turned back {back}, {yd:.0f} yd")
    print(f"  in all: turned back {n}, {lost:.0f} yd, {secs:.0f} s of the members turned back")
