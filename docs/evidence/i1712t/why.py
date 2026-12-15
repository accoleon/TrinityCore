import sys, sqlite3, json, math, re, collections
db, slog, enc, t0, t1 = sys.argv[1], sys.argv[2], int(sys.argv[3]), float(sys.argv[4]), float(sys.argv[5])
c = sqlite3.connect('file:%s?mode=ro' % db, uri=True)
inst, opened = c.execute('select instance_id, opened_ms from encounter where id=?', (enc,)).fetchone()
carriers = set()
for l in open(slog, errors='replace'):
    m = re.search(r'\[3421 t=([0-9.]+)s i%d\] Ithraz \(\d+\) casts 1290814 Coiling Ichor on (\S+)' % inst, l)
    if m and t0 - 2 <= float(m.group(1)) <= t1: carriers.add(m.group(2))
a, b = opened + t0 * 1000, opened + t1 * 1000
for g, n, r in c.execute('select guid,name,role from encounter_player where encounter=? order by role,name', (enc,)).fetchall():
    if r in ('tank', 'healer'): continue
    pts = c.execute('select t,x,y from event where guid=? and t between ? and ? and x is not null order by t', (g, a, b)).fetchall()
    mv = sum(min(math.hypot(q[1] - p[1], q[2] - p[2]), 40) for p, q in zip(pts, pts[1:]))
    dmg = c.execute("select coalesce(sum(json_extract(payload,'$.amount')),0) from event where guid=? and feature='damage' and type='done' and t between ? and ?", (g, a, b)).fetchone()[0]
    legs = collections.Counter(x for (x,) in c.execute("select json_extract(payload,'$.caller') from event where guid=? and feature='steer' and type='leg' and t between ? and ?", (g, a, b)))
    moves = collections.Counter(x for (x,) in c.execute("select json_extract(payload,'$.why') from event where guid=? and feature='encounter' and type='move' and t between ? and ?", (g, a, b)))
    gates = collections.Counter(x for (x,) in c.execute("select coalesce(json_extract(payload,'$.gate'),json_extract(payload,'$.result')) from event where guid=? and feature='rotation' and type in ('cast','cast_refused') and json_extract(payload,'$.what') is not 'cast' and t between ? and ?", (g, a, b)))
    haz = collections.Counter('%s:%s' % x for x in c.execute("select json_extract(payload,'$.what'), json_extract(payload,'$.source') from event where guid=? and feature='avoid' and type='hazard' and json_extract(payload,'$.what') not in ('clear') and t between ? and ?", (g, a, b)))
    print('%-7s %-13s %5.0f k/s  moved %5.1f  legs %s  enc.move %s  haz %s  gates %s' % ('CARRIER' if n in carriers else '', n, dmg / (t1 - t0) / 1000, mv, dict(legs.most_common(3)), dict(moves.most_common(2)), dict(haz.most_common(3)), dict(gates.most_common(3))))
