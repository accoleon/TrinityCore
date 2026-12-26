from lib import *; import json
P=ours('/tmp/rv/rv.sqlite','blood')[1]
for t,ty,pl in P.d.execute("select t,type,payload from event_row where run_id=? and instance_id=? and feature='pull' and type in ('capacity','leftover','engaged','add','pull','route_pull') and t between ? and ? order by t",(P.run,P.inst,P.st+80000,P.st+240000)):
    d=json.loads(pl); s=round((t-P.st)/1000,1)
    if ty=='capacity' and d.get('result')=='decide': print(s,'decide',d['chain'],d['candidates'],'chosen',d['chosen'],'beside',d['beside'],d['reason'])
    elif ty=='leftover' and d.get('result') in('overlap','walk_on','boss_joined','too_heavy','joined'): print(s,'leftover',d['result'],d.get('route_pull'),d.get('creatures'),'chance',d.get('chance'),'spare',d.get('spare_s'))
    elif ty in('engaged','add') and (ty=='add' or not d.get('in_pack') or d.get('entry')==245855): print(s,ty,{k:d.get(k) for k in('name','spawn_id','in_pack','victim','why','by','reason')})
    elif ty in('pull','route_pull'): print(s,ty,d.get('result'),d.get('route_pull'),d.get('name'))
u=C.defaultdict(list)
for t,n in P.d.execute("select e.t,json_extract(payload,'$.result') from event_row e where run_id=? and instance_id=? and feature='wipe' order by t",(P.run,P.inst)): print('wipe',round((t-P.st)/1000),n)
print(P.d.execute("select u.guid,min(c.begin_ms-?)/1000,max(c.end_ms-?)/1000,c.begin_x,c.begin_y from creature_combat c join unit u on u.id=c.unit where c.run_id=? and c.instance_id=? and u.entry=245855 group by 1 order by 2",(P.st,P.st,P.run,P.inst)).fetchall())
