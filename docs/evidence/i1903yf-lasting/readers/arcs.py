"""arcs.py ARCHIVE [RUN]: the Arc Lightnings 1297778 and Lightning Bolts 1246687 of Stormbound Mystics 245139 begun and completed; for each completed Arc Lightning the
kick orders on it, and for each step in to a caster whether the member got the caster in its reach (`fired`) with the height between them at the end."""
import collections as C, json, math, sqlite3, sys
c = sqlite3.connect(f'file:{sys.argv[1]}?mode=ro', uri=True); run = int(sys.argv[2]) if len(sys.argv) > 2 else c.execute('select max(run_id) from run').fetchone()[0]
beg, end, info = C.defaultdict(set), C.defaultdict(set), {}
for ty, d in (('enemy_cast_begin', beg), ('enemy_cast', end)):
    for t, p in c.execute('select t,payload from event_row where run_id=? and type=?', (run, ty)):
        j = json.loads(p)
        if j.get('caster_entry') == 245139 and j.get('spell') in (1297778, 1246687): d[j['spell']].add((j.get('instance_id'), j['caster_guid'], j['cast_id'])); info[j.get('instance_id'), j['cast_id']] = t
for s, n in ((1297778, 'Arc Lightning'), (1246687, 'Lightning Bolt')): print(n, 'begun', len(beg[s]), 'completed', len(beg[s] & end[s]))
def crowd(i, g, t):   # each member at the cast's moment T: yards to the caster in three dimensions, seconds since its last interrupt
    s = next((r for u in low[g] for r in [c.execute('select x,y,z from creature_sample where run_id=? and instance_id=? and unit=? and t between ? and ? order by t desc limit 1', (run, i, u, t - 1500, t + 50)).fetchone()] if r), None)
    out = []
    for m, n in c.execute('select distinct s.guid, k.name from member_sample s join keystone_member k on k.guid=s.guid where s.run_id=? and s.instance_id=? and s.t between ? and ?', (run, i, t - 700, t + 50)).fetchall():
        at = c.execute('select x,y,z from member_sample where run_id=? and guid=? and t<=? order by t desc limit 1', (run, m, t + 50)).fetchone()
        last = c.execute("select max(t) from event_row where run_id=? and guid=? and type='order' and t<=? and payload like '%\"kind\":\"kick\"%' and payload like '%\"state\":\"fired\"%'", (run, m, t)).fetchone()[0]
        out.append(f"{n} {math.dist(at, s) / 100 if s else -1:.0f} yd, last interrupt {f'{(t - last) / 1000:.0f} s ago' if last else 'none'}")
    return out
low = C.defaultdict(list)
for u, l in c.execute('select id,low from unit'): low[l].append(u)
orders = C.defaultdict(list)
for t, i, p in c.execute("select t,instance_id,payload from event_row where run_id=? and feature='controller' and type='order' and payload like '%\"kind\":\"kick\"%' order by t", (run,)):
    j = json.loads(p); orders[i, j['cast_id']].append((t, j))
for i, g, k in sorted(beg[1297778] & end[1297778]):
    print('completed: instance', i, 'caster', g, 'cast', k)
    for t, j in orders[i, k]: print('   ', t - info[i, k], j['bot'], j['kick_spell'], j['state'], j['reason'], 'step_in', j['step_in'])
    print('    at its end:', '; '.join(crowd(i, g, info[i, k])))
last = {}
for (i, k), v in orders.items():
    for t, j in v: last[i, j['order_id']] = (t, j)
n = C.Counter(); high = C.Counter(); rows = []
for (i, _), (t, j) in last.items():
    if not j['cast_id'] or j['state'] not in ('fired', 'landed', 'refused', 'cancelled'): continue
    st = 'fired' if j['state'] == 'landed' else j['state']; n[st, j['reason'], j['step_in']] += 1
    g = c.execute("select guid from keystone_member where name=?", (j['bot'],)).fetchone()
    m = g and c.execute('select x,y,z from member_sample where run_id=? and guid=? and t between ? and ? order by t desc limit 1', (run, g[0], t - 700, t + 50)).fetchone()
    s = next((r for u in low[j['caster_guid']] for r in [c.execute('select x,y,z from creature_sample where run_id=? and instance_id=? and unit=? and t between ? and ? order by t desc limit 1', (run, i, u, t - 1200, t + 50)).fetchone()] if r), None)
    if m and s and j['kick_spell'] in (1766, 6552, 47528):
        flat, up = math.dist(m[:2], s[:2]) / 100, abs(m[2] - s[2]) / 100
        if up >= 2.0: high[st, j['reason']] += 1; rows.append((t, j['bot'], j['spell_name'], j['caster_entry'], st, j['reason'], f'{flat:.1f} yd off, {up:.1f} yd of height'))
print('kick orders by end', dict(n)); print('melee kick orders with 2 yd of height and more', dict(high))
for r in sorted(rows): print('  ', *r[1:])
