# the burst steps of ridge and snow that expired with `range`: the member's distance to its tank and the tank's nearest pack each second from the step's moment, and its target orders. usage: away.py DB RUN
import sys,sqlite3,json,collections as C
d=sqlite3.connect(f"file:{sys.argv[1]}?mode=ro",uri=True); run=int(sys.argv[2]); S=C.Counter()
for t,g,i,p in d.execute("select t,guid,instance_id,payload from event_row where run_id=? and type='order' and payload like '%\"burst\"%' and payload like '%expired%' and payload like '%range%' order by t",(run,)).fetchall():
    j=json.loads(p)
    if j.get('state')!='expired': continue
    guid=j.get('bot_guid') or g
    tank=[a for a,s in d.execute("select m.guid,m.spec from keystone_member m join keystone_run k on k.id=m.keystone_run where k.run_id=? and k.instance_id=?",(run,i)) if s in(250,268,104,66,73,581)]
    out=[]
    for k in range(-8,1,2):
        a=d.execute("select x,y from member_sample where run_id=? and guid=? and t<=? order by t desc limit 1",(run,guid,t+k*1000)).fetchone()
        b=d.execute("select x,y from member_sample where run_id=? and guid=? and t<=? order by t desc limit 1",(run,tank[0],t+k*1000)).fetchone() if tank else None
        out.append(round(((a[0]-b[0])**2+(a[1]-b[1])**2)**.5/100,1) if a and b else None)
    o=[(round((a-t)/1000,1),q.get('role') or q.get('target_role'),q.get('target_entry'),q['state'][:5],q.get('reason')) for a,q in ((a,json.loads(x)) for a,x in d.execute("select t,payload from event_row where run_id=? and instance_id=? and type='order' and t between ? and ? and payload like '%\"target\"%'",(run,i,t-12000,t))) if (q.get('bot_guid')==guid or q.get('bot')==j.get('bot')) and q['state'] in('accepted','issued')]
    print(i,j.get('bot'),j.get('spell'),'held',j.get('held'),'yd to tank',out,'orders',o[-4:]); S[j.get('held')]+=1
print(S)
