"""holds.py ARCHIVE..: every wait before a jailer's leg for the storm on the ridge (jail_wait why=hazard): the seconds until it blows, the tank's place, and the straight yards from there over the legs left to
the gather's stand at The Winter Squall (4519, -5300); what followed. Beside it the legs that went on."""
import sys,json,sqlite3,math
S=(4519.3,-5300.5)
for db in sys.argv[1:]:
    c=sqlite3.connect(f'file:{db}?mode=ro',uri=True)
    for k,run,ins in c.execute('select id,run_id,instance_id from keystone_run order by instance_id').fetchall():
        m=c.execute("select guid,name from keystone_member where keystone_run=? and role='tank'",(k,)).fetchone()
        if not m: continue
        R=[(t,json.loads(p)) for t,p in c.execute("select t,payload from event_row where run_id=? and instance_id=? and feature='pull' and type='chain' order by t",(run,ins))]
        for t,p in R:
            if p.get('result') not in('jail_wait','jail_go') or p.get('entry')!=241876 or p.get('why') not in('hazard','none'): continue
            x=c.execute('select x/100.0,y/100.0 from member_sample where run_id=? and guid=? and t<=? order by t desc limit 1',(run,m[0],t)).fetchone()
            w=c.execute("select t,payload from event_row where run_id=? and instance_id=? and feature='shelter' and type='phase' and t>? order by t limit 1",(run,ins,t)).fetchone()
            if not w or w[0]-t>30000 or not json.loads(w[1]).get('ms_until_wind') or json.loads(w[1])['result']!='seek': continue
            u=(w[0]+json.loads(w[1])['ms_until_wind']-t)/1000
            if u>25: continue
            print(db[:2],m[1][-2:],p['result'],p['why'],f"storm in {u:.1f} s, tank ({x[0]:.0f},{x[1]:.0f}), jailer {p.get('leg_yd',0):.0f} yd, stand {math.dist(x,S):.0f} yd, near dealers {p.get('near')}/{p.get('dealers')}, tank {p.get('tank_hp_pct',0):.0f} %")
