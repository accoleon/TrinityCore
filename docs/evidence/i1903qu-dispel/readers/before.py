#!/usr/bin/env python3
"""before.py DB RUN INSTANCE SECOND MEMBER [BACK] - the seconds before a death: the healer's casts and dispels, the dispellable auras in the party with the loss
their order named, and the member's health."""
import json, sqlite3, sys
db, run, i, sec, name = sys.argv[1], int(sys.argv[2]), int(sys.argv[3]), float(sys.argv[4]), sys.argv[5]; back = float(sys.argv[6]) if len(sys.argv) > 6 else 10
c = sqlite3.connect(f'file:{db}?mode=ro', uri=True)
ks, s = c.execute('select id,started_ms from keystone_run where run_id=? and instance_id=?', (run, i)).fetchone()
h, hn = c.execute("select guid,name from keystone_member where keystone_run=? and role='healer'", (ks,)).fetchone()
g = c.execute('select guid from bot where name=?', (name,)).fetchone()[0]
a, b = s+int((sec-back)*1000), s+int(sec*1000)+300; out = []
for t, w, f, ty, pl in c.execute("select t,guid,feature,type,payload from event_row where run_id=? and instance_id=? and t between ? and ? order by id", (run, i, a, b)):
    d = json.loads(pl); x = d.get('what')
    if f == 'dispel' and ty == 'applied': out.append((t, f"AURA {d['aura_name']} on {d['target']}"))
    elif f == 'dispel' and ty == 'ended': out.append((t, f"aura app {d['app']} ended {d['why']}"))
    elif w == h and ty == 'cast_verified': out.append((t-d.get('read_ms', 0), f"healer {d['spell']} -> {d['target']} {100*d['hp_from']//max(1, d.get('max_hp') or 900000)}%"))
    elif w == h and ty == 'dispel_cast': out.append((t, f"healer DISPEL {d['spell']} -> {d['target']} ({d['row']})"))
    elif ty == 'order' and d.get('kind') == 'dispel' and d['state'] == 'issued': out.append((t, f"order {d['bot']}: {d['spell_name']} on {d['target']} loss {d['loss_pct']:.0f}%"))
    elif x == 'deadly_dispel': out.append((t, f"BREAKS {d['spell']}"))
for t, hp, m in c.execute('select t,hp,max_hp from member_sample where guid=? and t between ? and ? order by t', (g, a, b)): out.append((t, f'   {name} {100*hp//max(1, m)}%'))
print(f'== i{i} {sec:.0f} s {name}, healer {hn}')
for t, x in sorted(out): print(f'{(t-s)/1000:7.1f} {x}')
