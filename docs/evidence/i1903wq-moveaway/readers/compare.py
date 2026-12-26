"""The second gather of two sets: patrol 11000565 joined, the party's damage per second (first blow to last on the creatures that began their fight there), damage in the first 75 s,
the tank's damage taken per second in both windows (health removed and absorbed), deaths. Two-sided p of a permutation test on the means. compare.py OLD.sqlite NEW.sqlite"""
import random, sqlite3, statistics, sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).parent))
from gatherstart import start
def keys(db):
    c = sqlite3.connect(f"file:{db}?mode=ro", uri=True); out = []
    for k, inst, st in c.execute("select id,instance_id,started_ms from keystone_run order by id").fetchall():
        lab, = c.execute("select substr(name,-2) from keystone_member where keystone_run=? limit 1", (k,)).fetchone()
        tank, = c.execute("select guid from keystone_member where keystone_run=? and role='tank'", (k,)).fetchone()
        z = start(c, k, inst, st)
        if not z: print(lab, "no gather"); continue
        a = st + z * 1000; end = st + 240000
        units = """select unit from creature_combat where instance_id=? and begin_x between 4100 and 4240 and begin_y between -5210 and -5080 and begin_ms between ? and ?"""
        d = c.execute(f"select t,amount from damage_done where t between ? and ? and guid in (select guid from keystone_member where keystone_run=?) and target in ({units}) order by t", (a, end, k, inst, st, end)).fetchall()
        alive = c.execute(f"select count(*) from creature_combat where unit in ({units}) and instance_id=? and (end_ms is null or end_ms>?)", (inst, st, end, inst, end)).fetchone()[0]
        z1 = d[-1][0]
        tk = c.execute("select t,coalesce(health_removed,0)+coalesce(absorbed,0) from damage_taken where guid=? and instance_id=? and t between ? and ?", (tank, inst, a, z1)).fetchall()
        joined = c.execute("select min(cc.begin_ms) from creature_combat cc join unit u on u.id=cc.unit where cc.instance_id=? and u.entry=245855 and cc.begin_x between 4140 and 4215 and cc.begin_y between -5160 and -5060 and cc.begin_ms between ? and ?", (inst, st + (60000 if z > 60 else 0), end)).fetchone()[0]
        deaths = c.execute("select count(*) from damage_taken where killed=1 and instance_id=? and guid in (select guid from keystone_member where keystone_run=?) and t between ? and ?", (inst, k, a - 15000, z1)).fetchone()[0]
        r = dict(key=lab, begins=z, lasts=(z1-a)/1000, dps=sum(x for _, x in d)/(z1-a)/1000, d75=sum(x for t, x in d if t <= a+75000)/1e6, taken=sum(x for _, x in tk)/(z1-a), t75=sum(x for t, x in tk if t <= a+75000)/75e3, joined=joined and (joined-st)/1000, deaths=deaths, creatures=c.execute(f"select count(*) from ({units})", (inst, st, end)).fetchone()[0])
        out.append(r); print("  %(key)s begins %(begins).0f lasts %(lasts).0f s, creatures %(creatures)d, %(dps).2fM a second, first 75 s %(d75).0fM; tank takes %(taken).0fk a second, first 75 s %(t75).0fk; patrol joined %(joined)s, deaths %(deaths)d" % r)
    return out
def p(a, b):
    random.seed(3); o = abs(statistics.mean(a)-statistics.mean(b)); v = a+b; n = 0
    for _ in range(20000):
        random.shuffle(v); n += abs(statistics.mean(v[:len(a)])-statistics.mean(v[len(a):])) >= o - 1e-9
    return n/20000
S = []
for db in sys.argv[1:]: print(Path(db).name); S.append(keys(db))
if len(S) == 2:
    for f in ("dps", "d75", "taken", "t75", "lasts"):
        a, b = ([r[f] for r in s] for s in S)
        print("%-6s mean %.2f -> %.2f ratio %.3f, median %.2f -> %.2f ratio %.3f, p %.2f" % (f, statistics.mean(a), statistics.mean(b), statistics.mean(b)/statistics.mean(a), statistics.median(a), statistics.median(b), statistics.median(b)/statistics.median(a), p(a, b)))
    print("patrol joined", *(f"{sum(bool(r['joined']) for r in s)} of {len(s)}" for s in S), "deaths", *(sum(r["deaths"] for r in s) for s in S))
