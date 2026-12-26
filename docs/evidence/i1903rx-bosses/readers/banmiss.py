"""banmiss.py DB: what the holder did between a Banish order's fired and its landed or missed state."""
import sqlite3,json,sys
d=sqlite3.connect(f'file:../db/{sys.argv[1]}.sqlite?mode=ro',uri=True)
rows=[(t,g,i,json.loads(p)) for t,g,i,p in d.execute("select t,guid,instance_id,payload from event_row where run_id=3 and type='order' and payload like '%\"boss_add\"%' order by t")]
op={i:o for i,o in d.execute('select instance_id,opened_ms from encounter where run_id=3 and encounter_id=3208')}
for t,g,i,q in rows:
    if q['state'] not in('missed','landed') : continue
    f=[x for x in rows if x[2]==i and x[3]['order_id']==q['order_id'] and x[3]['state']=='fired']
    a=f[0][0] if f else t-1500
    S=[s for s, in d.execute('select spell from member_sample where run_id=3 and guid=? and t between ? and ? order by t',(g,a-200,t+300))]
    E=[('%.1f'%((tt-a)/1000),ty,json.loads(p).get('spell') or json.loads(p).get('what'),json.loads(p).get('why') or json.loads(p).get('reason')) for tt,ty,p in d.execute("select t,type,payload from event_row where run_id=3 and guid=? and t between ? and ? and feature in('rotation','hold','movement') and type in('stop_cast','cast_failed','cast_verified','interrupted','fail','refused','cast_stopped','press')",(g,a-100,t+1000))]
    print(i,'%.1f'%((a-op.get(i,a))/1000),q['state'],q['reason'],'after %.1f s'%((t-a)/1000),'casting',S,E[:7])
