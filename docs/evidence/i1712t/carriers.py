import sys, sqlite3, json, math, re
db, slog, enc, t0, t1 = sys.argv[1], sys.argv[2], int(sys.argv[3]), float(sys.argv[4]), float(sys.argv[5])
c = sqlite3.connect('file:%s?mode=ro' % db, uri=True)
inst, opened = c.execute('select instance_id, opened_ms from encounter where id=?', (enc,)).fetchone()
carriers = set()
for l in open(slog, errors='replace'):
    m = re.search(r'\[3421 t=([0-9.]+)s i%d\] Ithraz \(\d+\) casts 1290814 Coiling Ichor on (\S+)' % inst, l)
    if m and t0 <= float(m.group(1)) <= t1: carriers.add(m.group(2))
pl = {g: (n, r) for g, n, r in c.execute('select guid,name,role from encounter_player where encounter=?', (enc,))}
rows = []
for g, (n, r) in pl.items():
    pts = c.execute('select t,x,y from event where guid=? and t between ? and ? and x is not null order by t', (g, opened + t0 * 1000, opened + t1 * 1000)).fetchall()
    mv = sum(min(math.hypot(b[1] - a[1], b[2] - a[2]), 40) for a, b in zip(pts, pts[1:]))
    haz = c.execute("select count(*) from event where guid=? and feature='avoid' and type='hazard' and t between ? and ? and json_extract(payload,'$.source')='Coiling Ichor'", (g, opened + t0 * 1000, opened + t1 * 1000)).fetchone()[0]
    selfh = c.execute("select count(*) from event where guid=? and feature='avoid' and type='hazard' and t between ? and ? and json_extract(payload,'$.source')='Coiling Ichor' and json_extract(payload,'$.hazard_yd')<0.5", (g, opened + t0 * 1000, opened + t1 * 1000)).fetchone()[0]
    dmg = c.execute("select coalesce(sum(json_extract(payload,'$.amount')),0) from event where guid=? and feature='damage' and type='done' and t between ? and ?", (g, opened + t0 * 1000, opened + t1 * 1000)).fetchone()[0]
    rows.append((n in carriers, r, n, mv, haz, selfh, dmg / (t1 - t0) / 1000))
for x in sorted(rows, key=lambda x: (-x[0], x[1], -x[3])):
    print('%-7s %-6s %-13s moved %5.1f yd  ichor orders %3d (hazard_yd<0.5: %3d)  %6.0f k/s' % ('CARRIER' if x[0] else '', x[1], x[2], x[3], x[4], x[5], x[6]))
