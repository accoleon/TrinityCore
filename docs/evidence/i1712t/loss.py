import sys, sqlite3, re
db, slog, encs = sys.argv[1], sys.argv[2], [int(x) for x in sys.argv[3].split(',')]
a0,a1,b0,b1 = [float(x) for x in sys.argv[4:8]]
c = sqlite3.connect('file:%s?mode=ro' % db, uri=True)
lines = open(slog, errors='replace').read().splitlines()
tot = {}
for enc in encs:
    inst, opened = c.execute('select instance_id, opened_ms from encounter where id=?', (enc,)).fetchone()
    carriers = set()
    for l in lines:
        m = re.search(r'\[3421 t=([0-9.]+)s i%d\] Ithraz \(\d+\) casts 1290814 Coiling Ichor on (\S+)' % inst, l)
        if m and b0 <= float(m.group(1)) <= b1: carriers.add(m.group(2))
    for g, n, r in c.execute('select guid,name,role from encounter_player where encounter=?', (enc,)):
        if r in ('tank', 'healer'): continue
        def rate(t0, t1):
            return c.execute("select coalesce(sum(json_extract(payload,'$.amount')),0) from event where guid=? and feature='damage' and type='done' and t between ? and ?", (g, opened + t0*1000, opened + t1*1000)).fetchone()[0] / (t1 - t0) / 1000
        k = 'carrier' if n in carriers else 'other'
        x = tot.setdefault((enc, k), [0, 0, 0]); x[0] += 1; x[1] += rate(a0, a1); x[2] += rate(b0, b1)
for (enc, k), (n, ra, rb) in sorted(tot.items()):
    print('enc %d %-8s n=%2d  %5.0f k/s in %g-%g  ->  %5.0f k/s in %g-%g  (%.2f)  per-dps %.0f -> %.0f' % (enc, k, n, ra, a0, a1, rb, b0, b1, rb / ra if ra else 0, ra / n, rb / n))
