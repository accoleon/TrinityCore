"""stands.py DB...: the first gather of route log-24460440: first pull, when the tank stands with it, when the burst window opens and with how many creatures, the Spirit of Hunger's death,
the damage of the three dealers from 40 to 90 s, deaths by second 150. usage: python3 stands.py a.sqlite"""
import sqlite3, sys, json, os
rows = []
for f in sys.argv[1:]:
    d = sqlite3.connect(f'file:{f}?mode=ro', uri=True); rn = d.execute('select max(run_id) from keystone_run').fetchone()[0]
    un = dict(d.execute('select id,name from unit'))
    for k, i, s, lv in d.execute("select id,instance_id,started_ms,level from keystone_run where run_id=? and route='log-24460440'", (rn,)).fetchall():
        w = {}
        for t, p in d.execute("select t,payload from event_row where run_id=? and instance_id=? and type='burst_window' and t<? order by t", (rn, i, s + 100000)):
            p = json.loads(p)
            if p['window'] == 1: w.setdefault(p['result'], ((t - s) / 1000, p['at_tank'], p['fighting'], p['soon']))
        cc = d.execute('select unit,begin_ms,end_ms from creature_combat where run_id=? and instance_id=? and begin_ms<?', (rn, i, s + 60000)).fetchall()
        sp = next(((e or s) for u, b, e in cc if un.get(u) == 'Spirit of Hunger'), s)
        g = [x[0] for x in d.execute('select guid from keystone_member where keystone_run=? and spec in (62,266,261)', (k,))]
        pl = {x[0] for x in d.execute('select unit.id from unit join keystone_member m on m.name=unit.name where m.keystone_run=?', (k,))}
        dmg = sum(a or 0 for u, a in d.execute(f"select target,amount from damage_done where run_id=? and instance_id=? and guid in ({','.join(map(str, g))}) and t between ? and ?", (rn, i, s + 40000, s + 90000)) if u not in pl)
        n = d.execute("select count(*) from event_row where run_id=? and instance_id=? and feature='death' and type='died' and t<?", (rn, i, s + 150000)).fetchone()[0]
        st, op = w.get('stood') or w.get('opened'), w.get('opened')
        rows.append((op[0] if op else 999, f"{os.path.basename(f)[:4]} key {k} +{lv}: first pull {(min(b for _, b, _ in cc) - s) / 1000:.1f}, stood {st and round(st[0], 1)} ({st and st[1]} of {st and st[2]} at the tank), opened {op and round(op[0], 1)} ({op and op[1]} of {op and op[2]}, {op and op[3]} soon), Spirit dead {(sp - s) / 1000:.0f}, dealers {dmg / 1e6:.0f} M, deaths {n}"))
for _, r in sorted(rows): print(r)
