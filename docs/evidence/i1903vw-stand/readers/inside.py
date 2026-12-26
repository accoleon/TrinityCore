"""inside.py DB KEY SECOND...: the Volley casts around a second, sample by sample, and when each caster's fight ended."""
import sqlite3, sys
c = sqlite3.connect(f'file:{sys.argv[1]}?mode=ro', uri=True)
for a in sys.argv[2:]:
    l, s = a.split(':'); k, run, st, inst = c.execute("select k.id,k.run_id,k.started_ms,k.instance_id from keystone_run k join keystone_member m on m.keystone_run=k.id where substr(m.name,-2)=? limit 1", (l,)).fetchone()
    at = st + int(float(s) * 1000); print(l, s)
    for u, in c.execute("select distinct s.unit from creature_sample s join unit u on u.id=s.unit where s.run_id=? and s.instance_id=? and u.entry=245146 and s.t between ? and ?", (run, inst, at - 4000, at + 500)).fetchall():
        r = [(round((t - st) / 1000, 1), sp) for t, sp in c.execute("select t,spell from creature_sample where run_id=? and instance_id=? and unit=? and t between ? and ? order by t", (run, inst, u, at - 4000, at + 500))]
        e = [round((x - st) / 1000, 1) for x, in c.execute("select end_ms from creature_combat where run_id=? and instance_id=? and unit=? and end_ms is not null", (run, inst, u))]
        print('  caster', u, 'ended', e, 'casting', [t for t, sp in r if sp == 1246986], 'samples', len(r))
