"""run12-gaps.py DB:RUN ... : +20, The Hoardmonger's death to the Sentinel pull: each gap of more than 20 s with no party damage, where the tank stood, deaths in it, and the dungeon rows of the tank in it."""
import sys, json, sqlite3, collections as C, statistics as st
MEM = ("Viad", "Kuko", "Tufl", "Tret", "Saed")
for arg in sys.argv[1:]:
    db, R = arg.rsplit(':', 1); R = int(R); c = sqlite3.connect(f"file:{db}?mode=ro", uri=True); n = dict(c.execute('select guid,name from bot')); K = {}
    for t, g, p in c.execute("select t,guid,payload from event where run_id=? and feature='run' and type='keystone' order by t", (R,)):
        d = json.loads(p)
        if d['result'] == 'running' and g in n: K.setdefault(n[g][-2:], (t, d['level'], d['instance_id']))
    print('==', db.split('/')[-1]); tot = C.Counter()
    for s, (t0, lv, ins) in sorted(K.items()):
        if lv != 20: continue
        mem = {x[:4]: g for g, x in n.items() if x[-2:] == s and x[:4] in MEM}; q = ','.join(map(str, mem.values()))
        a = c.execute("select ended_ms from encounter where run_id=? and instance_id=? and name='The Hoardmonger' and result='kill' and opened_ms>=?", (R, ins, t0)).fetchone()
        b = c.execute("select opened_ms from encounter where run_id=? and instance_id=? and name='Sentinel of Winter' and opened_ms>=?", (R, ins, t0)).fetchone()
        if not a or not b: continue
        a, b = a[0], b[0]; prev = a
        ts = [t for t, p in c.execute(f"select t,payload from event where run_id=? and guid in ({q}) and feature='damage' and type='done' and t between ? and ? order by t", (R, a, b)) if '"target_entry":0' not in p] + [b]
        out = []
        for t in ts:
            if t - prev > 20000:
                pos = c.execute("select x,y from event where run_id=? and guid=? and x is not null and t<=? order by t desc limit 1", (R, mem['Kuko'], prev)).fetchone()
                dead = c.execute(f"select count(*) from event where run_id=? and guid in ({q}) and feature='death' and type='died' and t between ? and ?", (R, prev - 15000, t)).fetchone()[0]
                rows = C.Counter(f'{f}.{ty}' for f, ty in c.execute("select feature,type from event where run_id=? and guid=? and t between ? and ? and feature in ('pull','run','travel','carry','wipe','guide')", (R, mem['Kuko'], prev, t)))
                out.append(((prev - a) / 1000, (t - prev) / 1000, round(pos[0]), round(pos[1]), dead, dict(rows.most_common(5))))
                tot[(round(pos[0] / 40) * 40, round(pos[1] / 40) * 40)] += (t - prev) / 1000
            prev = t
        print(s, 'stretch %.0f s;' % ((b - a) / 1000), 'gaps > 20 s: total %.0f' % sum(o[1] for o in out))
        for o in out: print('    at +%.0f s, %.0f s long, tank (%d, %d), deaths %d, tank rows %s' % o)
    print('total gap s by tank place (40 yd cells):', [(k, round(v)) for k, v in tot.most_common(8)])
