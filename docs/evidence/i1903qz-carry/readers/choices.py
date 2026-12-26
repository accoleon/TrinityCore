"""What the tank's pull took and what it walked its pack to in the gathers' stands, by set. usage: choices.py SET|ARCHIVE ..."""
import sys; from tr import *
for s in sys.argv[1:]:
    d=db(s); rn,=d.execute('select max(run_id) from keystone_run').fetchone(); n=len(d.execute('select 1 from keystone_run where run_id=?',(rn,)).fetchall()); c=C.Counter()
    for r,st,p in d.execute("select k.route,k.started_ms,e.payload from event_row e join keystone_run k on k.run_id=e.run_id and k.instance_id=e.instance_id where e.run_id=? and e.type='stand' and e.t>=k.started_ms and k.route in('blood','log-24953478')",(rn,)):
        j=json.loads(p)
        if j.get('result') in('pull_in','stack_caster') and j['entry'] in(245139,245145): c[(j['result'],'Stormbound Mystic' if j['entry']==245139 else 'Bonded Beasttamer','25 yd and more' if j['creature_yd']>=25 else 'under 25 yd')]+=1
    print(s.split('/')[-1],'keys',n,dict(sorted(c.items())))
