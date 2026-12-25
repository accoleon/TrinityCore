# every gather decision after The Hoardmonger: creatures chosen of the gather, why, the spare seconds, projected and real fight. usage: sizes.py DB RUN
import sys,sqlite3,json
from parts import *
d=sqlite3.connect(f"file:{sys.argv[1]}?mode=ro",uri=True); run=int(sys.argv[2])
for inst,route,st in d.execute("select instance_id,route,started_ms from keystone_run where run_id=? order by route,instance_id",(run,)).fetchall():
    x=ours(d,run,inst,route,st)
    if not x: continue
    print('##',route,inst)
    for t,p in d.execute("select t,payload from event_row where run_id=? and instance_id=? and t>? and feature='pull' and type='capacity' and json_extract(payload,'$.result') in('decide','outcome') order by t",(run,inst,st+x['b'][0]*1000)):
        j=json.loads(p); s=(t-st)/1000
        if j['result']=='decide': print(f"  {s:.0f} chain {j['chain']} takes {j['chosen']} of {j['ceiling']} beside {j['beside']} {j['reason']}/{j['spare_why']} spare {j['spare_s']:.0f} share {j['spare_share_s']:.0f} extra {j['parts_extra_s']:.0f} deaths {j['whole_deaths']:.2f}->{j['parts_deaths']:.2f} chance {j['proj_death_chance']:.2f}/{j['max_death_chance']:.2f} kill {j['proj_kill_s']}")
        else: print(f"      {s:.0f} {j['outcome']} fight {j['fight_s']:.0f} (proj {j['proj_kill_s']}) dmg {j['damage']/1e6 if 'damage' in j else 0:.1f}M/s proj {j.get('proj_damage',0)/1e6:.1f} mean n {j.get('creatures_mean',0):.1f} tank min {j['tank_min_pct']:.0f}")
