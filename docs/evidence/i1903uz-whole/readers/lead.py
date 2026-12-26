"""lead.py ARCHIVE: how near the walk of patrol 11000565 the tank is from the Keen-Eyed Strikers' first fight to its stand (the second gather): least yards, seconds
nearer than 16.5 and 20 yd, * where the patrol joined."""
from common import *
import math
exec(open(__file__.rsplit('/', 1)[0] + '/walk.py').read())
for k, (label, run, inst, start, end, route, level) in KEYS.items():
    tank = guids(k, "tank")[0]
    b = c.execute("select min(begin_ms) from creature_combat cc join unit u on u.id=cc.unit where cc.run_id=? and cc.instance_id=? and u.entry=241816 and begin_x between 4205 and 4230 and begin_y between -5160 and -5130", (run, inst)).fetchone()[0]
    j = c.execute("select count(*) from creature_combat cc join unit u on u.id=cc.unit where cc.run_id=? and cc.instance_id=? and u.entry=245855 and begin_x>4145 and begin_x<4210 and begin_ms between ? and ?", (run, inst, start, end)).fetchone()[0]
    if not b: print(label, route[-8:], "no Strikers there"); continue
    out = []
    for t, x, y in c.execute("select t,x,y from member_sample where run_id=? and guid=? and t between ? and ? order by t", (run, tank, b - 2000, b + 60000)):
        out.append(((t - start) / 1000, x / 100, y / 100))
        if math.hypot(x / 100 - 4128, y / 100 + 5122) < 14: break
    d = [walk_yd(p[1], p[2]) for p in out]
    under = lambda yd: sum(max(0, min(3, q[0] - p[0])) for p, q, v in zip(out, out[1:], d) if v < yd)
    print(f"{label}{'*' if j else ' '} {route[-8:]} from {out[0][0]:.0f} to {out[-1][0]:.0f} least {min(d):.0f} yd, {under(16.5):.0f} s under 16.5, {under(20):.0f} s under 20")
