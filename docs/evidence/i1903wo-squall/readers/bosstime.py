"""bosstime.py ARCHIVE...: Sentinel of Winter 244100 per key: pull second, seconds to her death, deaths of members in the fight."""
import os, sqlite3, sys, statistics as st
for d in sys.argv[1:]:
    c = sqlite3.connect(f'file:{d}?mode=ro', uri=True); v = collections = None; out = {}
    for i, run, inst, s, route in c.execute("select id,run_id,instance_id,started_ms,route from keystone_run" + (f" where run_id in ({os.environ['RUNS']})" if os.environ.get("RUNS") else "")).fetchall():
        m = c.execute("select guid,name from keystone_member where keystone_run=?", (i,)).fetchall()
        r = c.execute("select f.begin_ms,f.end_ms,f.end_by from creature_combat f join unit u on u.id=f.unit where u.entry=244100 and f.run_id=? and f.instance_id=? and f.begin_ms>=? order by f.begin_ms", (run, inst, s)).fetchall()
        if not r or not m: continue
        b = r[0][0]; e = next((x[1] for x in r if x[2] == 'killed'), None)
        n = c.execute(f"select count(*) from event_row where feature='death' and type='died' and t between ? and ? and guid in ({','.join(str(g) for g, _ in m)})", (b, e or b + 400000)).fetchone()[0]
        out.setdefault(route, []).append((m[0][1][-2:], round((b - s) / 1000), round((e - b) / 1000) if e else None, n, len(r)))
    print(d)
    for k, x in out.items():
        t = [y[2] for y in x if y[2]]; print('  ', k, 'median', st.median(t) if t else None, 'of', len(t), 'key/pulled/seconds/deaths/fights', x)
