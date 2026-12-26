"""What the tank takes in the second gather, per second of the first 75 s, by source and spell, and what it had up: attackers in reach, defensive auras' share. taken.py OLD NEW"""
import sqlite3, sys, collections, statistics
from pathlib import Path
sys.path.insert(0, str(Path(__file__).parent))
from gatherstart import start
S = []
for db in sys.argv[1:3]:
    c = sqlite3.connect(f"file:{db}?mode=ro", uri=True); n = 0; A = collections.defaultdict(float); H = collections.Counter(); att = []; au = collections.Counter(); orig = 0; hpl = []; B = collections.defaultdict(float)
    outc = collections.Counter(); act = collections.Counter()
    for k, inst, st in c.execute("select id,instance_id,started_ms from keystone_run").fetchall():
        tank, = c.execute("select guid from keystone_member where keystone_run=? and role='tank'", (k,)).fetchone(); z = start(c, k, inst, st); a = st + z*1000; b = a + 75000; n += 1
        for t, e, sp, kind, out, o, dm, hr, ab, bl in c.execute("select d.t,u.entry||' '||u.name,d.spell,d.kind,d.outcome,d.original,d.damage,d.health_removed,d.absorbed,d.blocked from damage_taken d left join unit u on u.id=d.source where d.guid=? and d.instance_id=? and d.t between ? and ?", (tank, inst, a, b)):
            q = f"{e} {sp or 'melee'}"; A[q] += (hr or 0) + (ab or 0); H[q] += 1; orig += o or 0; outc[(kind, out)] += 1; B[int((t-a)//15000)] += (hr or 0) + (ab or 0)
        for sp, in c.execute("select json_extract(payload,'$.spell') from event_row where guid=? and instance_id=? and type='cast_verified' and t between ? and ?", (tank, inst, a, b)): act[sp] += 1
    S.append((n, A, H, orig, outc, B, act))
o, w = S
print("per key and second, first 75 s: what creatures struck with before the tank's own reductions %.0fk -> %.0fk" % (o[3]/o[0]/75e3, w[3]/w[0]/75e3))
print("by 15 s", ["%.0fk -> %.0fk" % (o[5][i]/o[0]/15e3, w[5][i]/w[0]/15e3) for i in range(5)])
for q in sorted(set(o[1]) | set(w[1]), key=lambda q: -max(o[1][q]/o[0], w[1][q]/w[0]))[:16]: print("  %-46s %6.1fk -> %6.1fk a second; hits a key %.1f -> %.1f; a hit %.0fk -> %.0fk" % (q, o[1][q]/o[0]/75e3, w[1][q]/w[0]/75e3, o[2][q]/o[0], w[2][q]/w[0], o[1][q]/max(1, o[2][q])/1e3, w[1][q]/max(1, w[2][q])/1e3))
for q in sorted(set(o[4]) | set(w[4]), key=str): print("  outcome", q, "%.1f -> %.1f a key" % (o[4][q]/o[0], w[4][q]/w[0]))
for q in sorted(set(o[6]) | set(w[6]), key=lambda q: -max(o[6][q], w[6][q]))[:26]: print("  tank casts", q, "%.2f -> %.2f a key" % (o[6][q]/o[0], w[6][q]/w[0]))
