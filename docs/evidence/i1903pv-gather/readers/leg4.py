from base import *
for n,(inst,st,m) in enumerate(K,1):
    bw=d.execute("select t from event_row where run_id=? and instance_id=? and type='burst_window' and payload like '%\"stood\"%' order by t",(rn,inst)).fetchone()
    for t,p in d.execute("select t,payload from event_row where run_id=? and instance_id=? and feature='pull' and type='approach' and t between ? and ? order by t",(rn,inst,st+7000,bw[0]+100)):
        j=json.loads(p)
        if j.get('when')=='plan' or j['leg'] not in(4,): continue
        print(n,'stood %.1f'%((bw[0]-st)/1e3),'%.1f'%((t-st)/1e3),j['when'],'from(%.0f,%.0f)'%(j['from_x'],j['from_y']),'len',round(j.get('length_yd',0)),j.get('on_way'),j.get('on_way_spawn'),'r%.1f line %.1f'%(j.get('on_way_radius',0),j.get('on_way_line_yd',0)),'(%.0f,%.0f)'%(j.get('on_way_x',0),j.get('on_way_y',0)),j['waypoints'],'|',j['tried'])
