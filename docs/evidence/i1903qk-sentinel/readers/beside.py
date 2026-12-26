#!/usr/bin/env python3
"""beside.py DB RUN: how far the Sentinel of Winter 244100 stands from each Fractured Shivercore 244759 as it dies (from where the core stands then: some are pulled along) and as the next Frozen Tempest 1235656 begins,
how long after its landing the boss is within 8 yd, and the storms' ticks from outside the eye."""
import math, sqlite3, sys, statistics as st
d = sqlite3.connect(f'file:{sys.argv[1]}?mode=ro', uri=True); run = int(sys.argv[2])
death, storm, reach, lived = [], [], [], []
for inst, in d.execute('select instance_id from keystone_run where run_id=?', (run,)).fetchall():
    B = d.execute("select t,c.x/100.0,c.y/100.0,spell from creature_sample c join unit u on u.id=c.unit where run_id=? and instance_id=? and u.entry=244100 order by t", (run, inst)).fetchall()
    S = [t for i, (t, sp) in enumerate([(b[0], b[3]) for b in B if b[3] == 1235656]) if True]
    begins = [t for i, t in enumerate(S) if i == 0 or t - S[i - 1] > 20000]
    near = lambda t: min(B, key=lambda b: abs(b[0] - t), default=None)
    for b, bx, by0, e, by, x, y in d.execute("select begin_ms,begin_x,begin_y,end_ms,end_by,coalesce(end_x,begin_x),coalesce(end_y,begin_y) from creature_combat c join unit u on u.id=c.unit where run_id=? and instance_id=? and u.entry=244759", (run, inst)):
        yd = lambda p: math.hypot(p[1] - x, p[2] - y)
        if by == 'killed':
            death.append(yd(near(e))); lived.append((e - b) / 1000)
            r = [p[0] for p in B if b <= p[0] <= e and yd(p) <= 8]; reach.append((r[0] - b) / 1000 if r else None)
        n = next((t for t in begins if t > b), None)
        if n and n - b < 40000 and e and e > n - 6000: storm.append(yd(near(n)))
q = lambda v: [round(x, 1) for x in st.quantiles(v, n=10)] if len(v) > 1 else v
print('boss to core as it dies', len(death), 'deciles', q(death), 'within 9.1 yd', sum(x <= 9.1 for x in death))
print('... as a storm begins, cores alive then or dead for less than 6 s', len(storm), 'deciles', q(storm), 'most', round(max(storm), 1) if storm else None)
r = [x for x in reach if x is not None]; print('boss within 8 yd of the core', len(r), 'of', len(reach), 'after s', q(r)); print('core lived s', q(lived))
