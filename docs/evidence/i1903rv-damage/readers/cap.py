from lib import *; import json,sys
p,route=sys.argv[1],sys.argv[2]; keys=sys.argv[3] if len(sys.argv)>3 else None
for i,P in enumerate(ours(p,route)):
    if keys and str(i) not in keys.split(','): continue
    end=P.d.execute('select * from keystone_run where id=?',(P.k,)).fetchone()
    fin=end[11] or end[10]
    print('## key',i,'end',end[10:14])
    for t,pl in P.d.execute("select t,payload from event_row where run_id=? and instance_id=? and feature='pull' and type='capacity' and json_extract(payload,'$.result')='decide' order by t",(P.run,P.inst)):
        d=json.loads(pl); s=(t-P.st)/1000
        print('%6.0f ch %s cand [%s] chosen %s %s/%s | left %.0f spare %.0f share %.0f pace %.2f | parts %s +%.0fs whole %.0fs death %.2f parts %.2f max %.2f'%(s,d.get('chain'),d.get('candidates','')[:90],d.get('chosen'),d.get('reason'),d.get('spare_why'),d.get('route_left_s') or 0,d.get('spare_s') or 0,d.get('spare_share_s') or 0,d.get('spare_pace') or 0,d.get('parts'),d.get('parts_extra_s') or 0,d.get('whole_kill_s') or 0,d.get('whole_deaths') or 0,d.get('parts_deaths') or 0,d.get('max_death_chance') or 0))
