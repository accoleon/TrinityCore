"""tender.py ARCHIVE.sqlite: per key where the third gather's Earthwhisper Tender is from the draw to its death or 360 s, its distance to the tank, and the tank's Death Grips."""
import json, math, sqlite3, sys
q = sqlite3.connect(f'file:{sys.argv[1]}?mode=ro', uri=True)
for i, k, s in q.execute('select instance_id,id,started_ms from keystone_run order by 1').fetchall():
    tk = q.execute('select guid from keystone_member where keystone_run=? and spec=250', (k,)).fetchone()[0]
    r = q.execute("select c.unit,c.begin_ms,c.end_ms from creature_combat c join unit u on u.id=c.unit where c.instance_id=? and u.entry=241814 and c.begin_ms>? order by 2 limit 1", (i, s + 200000)).fetchone()
    if not r: print(i, 'no Tender'); continue
    out = []
    for t, x, y, sp, hp, mx in q.execute('select t,x,y,spell,hp,max_hp from creature_sample where instance_id=? and unit=? and t between ? and ? order by t', (i, r[0], r[1], r[2] or s + 360000)).fetchall()[::4]:
        a = q.execute('select x,y from member_sample where instance_id=? and guid=? and t between ? and ? order by abs(t-?) limit 1', (i, tk, t - 1500, t + 1500, t)).fetchone()
        if a: out.append(f"{(t - s) / 1000:.0f}:({x / 100:.0f},{y / 100:.0f}){math.hypot(x - a[0], y - a[1]) / 100:.0f}{'c' if sp else ''}")
    g = [round((t - s) / 1000) for t, p in q.execute("select t,payload from event_row where instance_id=? and guid=? and type in('cast_verified','cast','pull_in','chain','stand') and payload like '%49576%' and t between ? and ? order by t", (i, tk, s + 200000, s + 360000))]
    print(i, 'grips', sorted(set(g)), ' '.join(out[:30]))
