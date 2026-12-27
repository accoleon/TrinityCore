"""slowstop.py ARCHIVE [LETTERS]: per play the slow stops (Capacitor Totem 192058) ordered for the Stormbound Mystics' casts: seconds into the cast, `before_kick`, how the casts they were for ended, any other stop or kick order on such a cast after the totem stood, and stops of any kind ordered per play."""
from common import *
import collections
let = sys.argv[2] if len(sys.argv) > 2 else None; tot = collections.Counter(); plays = 0
for k, (l, run, inst, s, e, route, lvl) in KEYS.items():
    if let and l[0] not in let: continue
    mine = set(guids(k)); plays += 1
    ev = [(t, ty, g, json.loads(p)) for t, ty, g, p in c.execute("select t,type,guid,payload from event_row where run_id=? and t between ? and ? and type in ('enemy_cast_begin','enemy_cast_end','enemy_cast','interrupt_outcome','stop_order','stop_cast','order') order by t,id", (run, s, e))]
    begs = [(t, p) for t, ty, g, p in ev if ty == 'enemy_cast_begin' and p['instance_id'] == inst and p['caster_entry'] == 245139]
    for t, ty, g, p in ev:
        if ty == 'stop_order' and p.get('instance_id') == inst: tot['stop orders'] += 1; tot['orders before a kick'] += bool(p.get('before_kick'))
        if ty != 'stop_cast' or g not in mine or p['spell'] != 192058: continue
        tot['Capacitor presses'] += 1; o = next((q for x, y, _, q in reversed(ev) if y == 'stop_order' and x <= t and q['spell'] == 192058 and q.get('instance_id') == inst), {})
        for b, q in begs:
            if not b <= t <= b + q['cast_ms']: continue
            key = (q['cast_id'], q['caster_guid']); end = next((x for x, y, _, z in ev if y == 'enemy_cast_end' and (z['cast_id'], z['caster_guid']) == key), None)
            how = 'completed' if any(y == 'enemy_cast' and (z['cast_id'], z['caster_guid']) == key for _, y, _, z in ev) else 'kicked' if any(y == 'interrupt_outcome' and (z['cast'], z['victim_guid']) == key and z['result'] == 'interrupted' for _, y, _, z in ev) else 'stopped'
            other = [(round((x - t) / 1000, 2), spell(z['spell'])) for x, y, _, z in ev if y == 'stop_order' and t < x < b + q['cast_ms'] and z.get('instance_id') == inst and f"{q['caster_entry']}:{q['spell']}" in z['casts']]
            tot[how] += 1; tot['another stop after it'] += bool(other)
            print(l, f"{sec(k, b):.1f} {spell(q['spell'])} cast {q['cast_ms']} ms, totem at {(t - b) / 1000:.2f}, before_kick {o.get('before_kick')}, {how} at {(end - b) / 1000 if end else -1:.2f}", other or '')
print('plays', plays, dict(tot))
