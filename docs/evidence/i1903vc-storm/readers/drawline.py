"""drawline.py ARCHIVE LABEL..: the ridge's draw row by row: seconds after the Frigid Maulers' first blow of each creature engaged, each chain row and each leg order, with the tank's place, and the storm's second."""
import sys,json,sqlite3
c=sqlite3.connect(f'file:{sys.argv[1]}?mode=ro',uri=True)
for lab in sys.argv[2:]:
    k,run,ins=c.execute("select k.id,k.run_id,k.instance_id from keystone_run k join keystone_member m on m.keystone_run=k.id where substr(m.name,-2)=? limit 1",(lab,)).fetchone()
    T=c.execute("select guid from keystone_member where keystone_run=? and role='tank'",(k,)).fetchone()[0]
    ev=[(t,ty,json.loads(p)) for t,ty,p in c.execute("select t,type,payload from event_row where run_id=? and instance_id=? and feature='pull' and type in('engaged','chain') order by t",(run,ins))]
    m=min((t for t,ty,p in ev if ty=='engaged' and p.get('spawn_id') in(12195071,12195072)),default=None)
    if not m: print(lab,'no Maulers');continue
    w=c.execute("select t,payload from event_row where run_id=? and instance_id=? and feature='shelter' and t between ? and ? and type in('phase','target')",(run,ins,m-20000,m+40000)).fetchall()
    ws=sorted({round((t+json.loads(p)['ms_until_wind']-m)/1000) for t,p in w if json.loads(p).get('ms_until_wind')})
    print('==',lab,'storm blows at',ws[:4])
    at=lambda t:c.execute('select x/100,y/100 from member_sample where guid=? and run_id=? and t<=? order by t desc limit 1',(T,run,t)).fetchone()
    for t,ty,p in ev:
        if m-14000<t<m+32000:
            if ty=='engaged': print(f'  {(t-m)/1000:+6.1f} engaged {p.get("entry")} {p.get("spawn_id")} tank {at(t)}')
            else: print(f'  {(t-m)/1000:+6.1f} chain',{x:(round(y,1) if isinstance(y,float) else y) for x,y in p.items() if x in('result','why','leg','legs','target','spot_yd','behind_yd','shelter_yd','chain','entry','stand','wait_ms','yd')},at(t))
