from lib import *
for p,i,s in(('pu',7,1405.7),('pu',8,1367.7),('pu',3,1297.7),('ox',11,1269.0),('pg',1,574.6),('pu',2,533.9)):
  for d,rn,i2,st,en,m in keys(p):
    if i2!=i: continue
    w=next(g for g,x,_,_ in m if x==71); wn=next(n for g,x,_,n in m if x==71); t=st+int(s*1000)
    print(f'\n== {p} {i} {s}')
    G=','.join(str(x[0]) for x in m)
    for tt,g,f,ty,pl in d.execute(f"select t,guid,feature,type,payload from event_row where run_id=? and t between ? and ? and instance_id=? and type in('order','defensive','defensive_hit','external_wait','defensive_hold','defensive_worth','entry','group_cooldown','defensive_order','guard_spent','defensive_skip','danger') order by t",(rn,t-10000,t+100,i)):
        j=json.loads(pl)
        if ty=='order' and (j.get('kind') in('kick','shelter') or (wn not in(j.get('bot'),j.get('target'),j.get('for')) and g!=w)): continue
        if ty=='entry' and (j.get('caster_entry') not in(245139,245146)): continue
        if ty in('external_wait',) and j.get('target')!=wn: continue
        if ty=='defensive_hit' and j.get('member')!=wn: continue
        if ty not in('external_wait','entry','order','defensive_hit') and g!=w: continue
        print(f'  {(tt-t)/1000:+.2f} {ty}',json.dumps({k:(round(v,1) if isinstance(v,float) else v) for k,v in j.items() if v not in('',0,None,False) and k not in('member','party','instance_id','group','order_id','target','bot','spell_name','target_guid')})[:420])
