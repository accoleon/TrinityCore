"""Our Brewmasters' Stagger cleared share at the first stand by the reference's method (mplus-compare survival's
reference side): cleared = absorbed into the pool - ticks (amount + absorbed) - the pool's change, the pool read as the
first and last tick's amount x 20; beside it the share from our stagger_cleared rows (the subcommand's ours side), and the
non-tick pool loss the rows do not name. Window: the stand -3 s to +29 s, cut at the tank's death.
usage: staggerref.py DB RUN [--skip SFX,...]"""
import sqlite3, json, sys
db, run = sys.argv[1], int(sys.argv[2])
skip = set(sys.argv[4].split(',')) if len(sys.argv) > 4 and sys.argv[3] == '--skip' else set()
c = sqlite3.connect(db)
tot = dict(pool_in=0, tick=0, cleared_ref=0, cleared_rows=0)
for g, name in c.execute("select guid,name from bot where class=10"):
    if name[-2:] in skip:
        continue
    st = c.execute("select min(t) from event where run_id=? and guid=? and feature='pull' and type='chain' and json_extract(payload,'$.result')='stand'", (run, g)).fetchone()[0]
    if not st:
        continue
    lo, hi = st - 3000, st + 29000
    death = c.execute("select min(t) from event where run_id=? and guid=? and feature='death' and type='died' and t>=?", (run, g, lo)).fetchone()[0]
    end = min(hi, death) if death else hi
    pool_in = tick = 0
    ticks = []
    for t, p in c.execute("select t,payload from event where run_id=? and guid=? and feature='damage' and type='taken' and t between ? and ? order by t", (run, g, lo, end)):
        d = json.loads(p)
        if d.get('spell') == 124255 and not d.get('source_entry'):
            tick += (d.get('damage') or 0) + (d.get('absorbed') or 0)
            ticks.append(d.get('damage') or 0)
            continue
        pool_in += d.get('staggered') or 0
    rows = sum(json.loads(p).get('amount') or 0 for (p,) in c.execute("select payload from event where run_id=? and guid=? and feature='damage' and type='stagger_cleared' and t between ? and ? and json_extract(payload,'$.spell')!=0", (run, g, lo, end)))
    dp = (ticks[-1] - ticks[0]) * 20 if ticks else 0
    cleared = pool_in - tick - dp
    for k, v in (('pool_in', pool_in), ('tick', tick), ('cleared_ref', cleared), ('cleared_rows', rows)):
        tot[k] += v
    print(f"{name:14s} alive {(end-lo)/1000:5.1f}s pool_in {pool_in/1e6:6.2f}M ticks {tick/1e6:5.2f}M pool change {dp/1e6:+5.2f}M "
          f"cleared(ref method) {cleared/max(pool_in,1):.2f} cleared(rows) {rows/max(pool_in,1):.2f}")
print(f"pooled: cleared share by the reference method {tot['cleared_ref']/max(tot['pool_in'],1):.2f}, by our rows {tot['cleared_rows']/max(tot['pool_in'],1):.2f}")
