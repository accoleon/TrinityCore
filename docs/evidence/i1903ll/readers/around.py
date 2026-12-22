"""around.py DB RUN SUFFIX T0 FROM TO - every event of a party between two reader seconds, damage rows folded"""
import json, sqlite3, sys, names as N
db, run, suf, a, b = sys.argv[1], int(sys.argv[2]), sys.argv[3], float(sys.argv[4]), float(sys.argv[5])
c = sqlite3.connect(f'file:{db}?mode=ro', uri=True); nm = N.of(c, run)
t0 = c.execute("select min(t) from event where run_id=? and ((feature='damage' and type in ('taken','done')) or (feature='heal' and type='done') or (feature='rotation' and type in ('cast_verified','cast_unverified')) or (feature='death' and type='died') or feature='wipe' or (feature='target' and type in ('threat_hold','assist','decision','attack')) or (feature='cooldown' and type='cast') or (feature='pull' and type in ('engaged','kill','stand','leftover')))", (run,)).fetchone()[0]
inst = None
for t, g, s, f, y, p, x, z in c.execute("select t,guid,subsystem,feature,type,payload,x,y from event where run_id=? and t between ? and ? order by t,id", (run, t0 + a * 1000, t0 + b * 1000)):
    n = nm.get(g, ''); d = json.loads(p)
    if not n.endswith(suf) and not (s == 'Group' and suf in p): continue
    if f in ('metrics', 'heal', 'steer', 'timeline', 'facing', 'perf'): continue
    if y == 'done': p = f"{d['spell']} {d['target_guid'][-5:]} {d['target_entry']} {d['amount']}"
    elif y == 'taken': p = f"{d.get('source')} {(d.get('source_guid') or '')[-5:]} {d['spell']} {d['outcome']} {d['health_removed']} hp {d['hp']}"
    elif y in ('white', 'stagger_cleared', 'pet_white'): continue
    print(f'{(t-t0)/1000:.2f} {n[:3]} {x or 0:.0f},{z or 0:.0f} {s}.{f}.{y} {p[:420]}')
