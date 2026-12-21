import sqlite3, json, sys, collections
db, run = sys.argv[1], int(sys.argv[2])
lo, hi = float(sys.argv[3]), float(sys.argv[4])
c = sqlite3.connect(db)
tot = collections.Counter(); casts = collections.Counter(); secs = 0
for g, name in c.execute("select guid,name from bot where class=10"):
    r = c.execute("select min(t) from event where run_id=? and guid=? and feature='pull' and type='chain' and json_extract(payload,'$.result')='stand'", (run, g)).fetchone()[0]
    if not r: continue
    td = c.execute("select min(t) from event where run_id=? and guid=? and feature='death' and type='died' and t>?", (run, g, r)).fetchone()[0] or 1 << 62
    a, b = r + lo * 1000, min(td, r + hi * 1000)
    if b <= a: continue
    secs += (b - a) / 1000
    for (p,) in c.execute("select payload from event where run_id=? and guid=? and feature='damage' and type='taken' and t between ? and ?", (run, g, a, b)):
        d = json.loads(p)
        for part in (d.get('absorbs') or '').split(','):
            if ':' in part:
                s, v = part.split(':')[:2]; tot[int(s)] += int(v)
    for (p,) in c.execute("select payload from event where run_id=? and guid=? and feature='rotation' and type='cast_verified' and t between ? and ?", (run, g, a, b)):
        d = json.loads(p); casts[d.get('spell')] += 1
print(f"window {lo}..{hi}, {secs:.0f} tank-alive s")
for s, v in tot.most_common(12): print(s, f"{v/secs/1000:.1f}k/s", "casts", casts.get(s, ''))
for s in (1241059, 322507, 115203, 115399, 132578, 119582, 322101): print('casts', s, casts[s], f"{casts[s]/secs*30:.2f} per 30 s")
