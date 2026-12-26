import sys; sys.path.insert(0,'.')
from lib import *
d=opendb('/home/accoleon/wowmidnight-runtime/evidence/i1903qz/wave'); rn=d.execute('select max(run_id) from keystone_run').fetchone()[0]
for I,T in((6,65.4),(7,205.6)):
    st=d.execute('select started_ms from keystone_run where run_id=? and instance_id=?',(rn,I)).fetchone()[0]; t=st+int(T*1000); print('--',I)
    for tt,pl in d.execute("select t,payload from event_row where run_id=? and instance_id=? and type='order' and t between ? and ? and payload like '%\"kind\":\"kick\"%' order by t",(rn,I,t-13000,t+2500)):
        j=json.loads(pl)
        if j['state'] in('issued','cancelled','refused','landed'): print('  ',round((tt-t)/1000,1),j['bot'][:6],j['caster_guid'],j['spell'],j['state'],j['reason'],'cost',round(j['cost'],2),'due',j['due_in_ms'],'open',int(j['cast_id']>0))
