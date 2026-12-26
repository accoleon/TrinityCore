"""Razor Dives up to second 110: overlap.py LOGDUMP ARCHIVE.sqlite...
Per key: the bleeds (member, start), the most at once, the seconds with two and three at once, the Strikers alive and when the first gather ends."""
import sqlite3, sys, collections as C
N = {264: 'RSham', 62: 'Arcane', 261: 'Sub', 104: 'Guard', 71: 'Arms'}
def sums(sp):
    n = [sum(a <= t / 2 < b for _, a, b in sp) for t in range(0, 220)]
    return max(n), sum(x == 2 for x in n) / 2, sum(x >= 3 for x in n) / 2
log, open_ = [], {}
for l in open(sys.argv[1]):
    f = l.rstrip('\n').split('|')
    if f[5] == '1238439' and f[1] == 'DebufF' and float(f[0]) < 110:
        if f[2] == 'applydebuff': open_[(f[3], f[6])] = float(f[0])
        elif f[2] == 'removedebuff':
            a = open_.pop((f[3], f[6]), None); log.append((f[6][:6], a if a is not None else float(f[0]) - 10, float(f[0])))
if log: print('log', [(m, round(a, 1)) for m, a, b in sorted(log, key=lambda x: x[1])], 'most, s with 2, s with 3+', sums(log))
for p in sys.argv[2:]:
    d = sqlite3.connect(f'file:{p}?mode=ro', uri=True); d.text_factory = lambda b: b.decode('utf8', 'replace')
    for k, rn, i, s0 in d.execute("select id,run_id,instance_id,started_ms from keystone_run where route like '%23351536' and run_id=(select max(run_id) from keystone_run) order by id").fetchall():
        sp = []
        for g, s in d.execute('select guid,spec from keystone_member where keystone_run=?', (k,)).fetchall():
            by = {}
            for t, src in d.execute('select t,source from damage_taken where run_id=? and guid=? and spell=1238439 and t between ? and ? order by t', (rn, g, s0, s0 + 110000)):
                t = (t - s0) / 1000
                if src in by and t - by[src][2] < 1.7: by[src][2] = t
                else:
                    by[src] = [N[s], t, t]; sp.append(by[src])
        sp = [x for x in sp if x[2] > x[1]]
        st = [((b - s0) / 1000, (e - s0) / 1000) for b, e in d.execute("select begin_ms,end_ms from creature_combat c join unit u on u.id=c.unit where c.run_id=? and instance_id=? and entry=241816 and begin_ms<?", (rn, i, s0 + 70000)) if e]
        dead = [(round((t - s0) / 1000), N[s]) for t, s in d.execute("select t,m.spec from event_row e join keystone_member m on m.guid=e.guid and m.keystone_run=? where run_id=? and instance_id=? and feature='death' and type='died' and t<?", (k, rn, i, s0 + 110000))]
        print(p.split('/')[-1], k, [(m, round(a, 1), round(b - a)) for m, a, b in sorted(sp, key=lambda x: x[1])], 'most, s with 2, s with 3+', sums(sp), 'Strikers', len(st), 'dead by', sorted(round(e) for _, e in st), 'deaths', dead)
