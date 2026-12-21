import sqlite3, json, sys, statistics
db, run = sys.argv[1], int(sys.argv[2])
c = sqlite3.connect(f"file:{db}?mode=ro", uri=True)
rows = []
for g, name in c.execute("select guid,name from bot where class=10"):
    st = c.execute("select min(t) from event where run_id=? and guid=? and feature='pull' and type='chain' and json_extract(payload,'$.result')='stand'", (run, g)).fetchone()[0]
    if not st: continue
    for (t,) in c.execute("select t from event where run_id=? and guid=? and feature='rotation' and type='cast_verified' and json_extract(payload,'$.spell')=119381 and t between ? and ? order by t", (run, g, st - 5000, st + 60000)):
        def win(a, b):
            inc = 0; src = set()
            for (p,) in c.execute("select payload from event where run_id=? and guid=? and feature='damage' and type='taken' and t>=? and t<?", (run, g, a, b)):
                d = json.loads(p)
                if d.get('spell') == 124255 and not d.get('source_entry'): continue
                inc += d.get('original', 0) or 0
                if d.get('source_guid'): src.add(d['source_guid'])
            return inc / ((b - a) / 1000), len(src)
        b, nb = win(t - 3000, t); d, nd = win(t, t + 3000); a, na = win(t + 3000, t + 6000)
        rows.append(((t - st) / 1000, b, d, a, nb, nd, na, name))
        break  # first Leg Sweep of the stand only
print("tank  s_from_stand  incoming/s 3s before | in stun 3s | 3s after   attackers before/in/after")
for r in sorted(rows, key=lambda r: r[7]): print(f"{r[7]} {r[0]:+6.1f}  {r[1]/1e3:7.0f}k {r[2]/1e3:7.0f}k {r[3]/1e3:7.0f}k   {r[4]}/{r[5]}/{r[6]}")
if rows:
    print("median ratio stun/before", round(statistics.median(r[2] / r[1] for r in rows if r[1]), 2), "stun/after", round(statistics.median(r[2] / r[3] for r in rows if r[3]), 2), "n", len(rows))
