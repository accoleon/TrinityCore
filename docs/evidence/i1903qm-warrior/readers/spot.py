from lib import *
for p,i,s,sp0 in(('pu',3,1297.7,71),('pu',3,1297.7,261),('ox',11,1269.0,261),('pb',6,1343.7,261),('oy',1,1212.1,261),('oy',10,1423.6,71)):
  for d,rn,i2,st,en,m in keys(p):
    if i2!=i: continue
    t=st+int(s*1000); w=next(g for g,x,_,_ in m if x==sp0); print(f'\n== {p} {i} {s} {sp0}')
    for tt,sub,f,ty,x,y,pl in d.execute("select t,subsystem,feature,type,x,y,payload from event_row where run_id=? and guid=? and t between ? and ? and type not in('aura','cast_verified','leg','party_sight') order by t",(rn,w,t-4200,t+100)):
        print(f'{(tt-t)/1000:+.2f} ({x and round(x,1)},{y and round(y,1)}) {f}.{ty}',pl[:230])
    print([ (round((a-t)/1000,2),x/100,y/100) for a,x,y in d.execute('select t,x,y from member_sample where run_id=? and guid=? and t between ? and ?',(rn,w,t-2600,t+300))])
    print('others spears',{(round(json.loads(pl)['hazard_x'],1),round(json.loads(pl)['hazard_y'],1),json.loads(pl).get('radius'),round((a+json.loads(pl).get('cast_left_ms',0)-t)/1000,1)) for a,pl in d.execute("select t,payload from event_row where run_id=? and instance_id=? and type='hazard' and payload like '%1247030%' and payload like '%\"ground\"%' and t between ? and ?",(rn,i,t-4200,t+100))})
