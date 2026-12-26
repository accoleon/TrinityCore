import sqlite3,json
d=sqlite3.connect('file:../db/rx.sqlite?mode=ro',uri=True)
O=[(t,g,i,json.loads(p)) for t,g,i,p in d.execute("select t,guid,instance_id,payload from event_row where run_id=3 and type='order' and payload like '%\"boss_add\"%' order by t")]
for t,g,i,q in O:
    if q['state']!='fired': continue
    m=[x for x in O if x[3]['order_id']==q['order_id'] and x[3]['state'] in('missed','landed')]
    if not m or m[0][3]['state']=='landed': continue
    print('MISS i',i,t)
    for tt,f,ty,p in d.execute("select t,feature,type,payload from event_row where run_id=3 and guid=? and t between ? and ? order by t",(g,t-700,t+1800)):
        q2=json.loads(p)
        if f in('metrics','heal','timeline','spacing') : continue
        print('   %+.2f'%((tt-t)/1000),f,ty,str({k:v for k,v in q2.items() if k in('kind','state','reason','spell','why','what','entries','by','victim','result','role')})[:200])
