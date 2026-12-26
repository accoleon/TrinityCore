from track import *
for n,(inst,st,m) in enumerate(K,1):
    for t,p,x,y in d.execute("select t,payload,x,y from event_row where run_id=? and instance_id=? and feature='pull' and type='chain' and (payload like '%\"result\":\"meets%' or payload like '%\"to_place\"%' or payload like '%\"regroup\"%' or payload like '%\"joined\"%' or payload like '%\"result\":\"stand\"%') and t<? order by t",(rn,inst,st+60000)):
        j=json.loads(p)
        o={}
        for a,g in m.items():
            q=d.execute('select x,y from member_sample where run_id=? and guid=? order by abs(t-?) limit 1',(rn,g,t)).fetchone(); o[a]=(q[0]/100,q[1]/100)
        print(n,'%.1f'%((t-st)/1e3),j['result'],{k:round(j[k],1) for k in('x','y','walk_yd','closes_sec','party_late_sec','place_sec','place_yd','spots','ground','ways','wakes','wait_yd') if k in j},'from tank',{a:round(math.dist(o['Brew'],v)) for a,v in o.items() if a!='Brew'})
