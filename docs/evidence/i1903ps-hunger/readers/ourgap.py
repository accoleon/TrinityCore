"""Our side of gap.py for Razor Dive: the first bleed tick of each Dive by its Striker. ourgap.py ARCHIVE.sqlite..."""
import sqlite3, sys, collections as C
G, near = [], 0
for p in sys.argv[1:]:
    d = sqlite3.connect(f'file:{p}?mode=ro', uri=True); d.text_factory = lambda b: b.decode('utf8', 'replace')
    for k, rn, i, s0 in d.execute('select id,run_id,instance_id,started_ms from keystone_run where run_id=(select max(run_id) from keystone_run)').fetchall():
        last, st = {}, []
        for t, src, g in d.execute('select t,source,guid from damage_taken where run_id=? and instance_id=? and spell=1238439 and t>=? order by t', (rn, i, s0)):
            if (src, g) not in last or t - last[(src, g)] > 2500: st.append((t, src))
            last[(src, g)] = t
        for (a, x), (b, y) in zip(st, st[1:]):
            if x != y and b - a < 30000: G.append((b - a) / 1000)
print('gaps', len(G), 'under 1 s', sum(x < 1 for x in G), 'under 3 s', sum(x < 3 for x in G), 'under 3.6 s', sum(x < 3.6 for x in G), 'by half seconds', sorted(C.Counter(int(x * 2) / 2 for x in G if x < 8).items()))
