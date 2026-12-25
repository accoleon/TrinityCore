# what became of every damage dealer's burst step that expired with `range`: the same press ordered again in the 90 s after it. usage: again.py DB RUN
import sys,sqlite3,json,collections as C
d=sqlite3.connect(f"file:{sys.argv[1]}?mode=ro",uri=True); run=int(sys.argv[2]); S=C.Counter()
R=[(t,i,json.loads(p)) for t,i,p in d.execute("select t,instance_id,payload from event_row where run_id=? and type='order' and payload like '%\"burst\"%' order by t",(run,))]
spec=dict(((i,n),s) for i,n,s in d.execute("select k.instance_id,m.name,m.spec from keystone_member m join keystone_run k on k.id=m.keystone_run where k.run_id=?",(run,)))
for t,i,j in R:
    if j.get('state')=='expired' and j.get('reason')=='range' and spec.get((i,j['bot'])) not in(65,256,257,264,250,268,104):
        later=[q for a,b,q in R if b==i and t<a<=t+90000 and q['bot']==j['bot'] and q.get('spell')==j.get('spell') and q.get('action')==j.get('action') and q['order_id']!=j['order_id']]
        end=[(q['state'],q.get('reason')) for q in later if q['state'] in('fired','refused','expired','cancelled')]
        S[('potion/trinket' if not j.get('spell') else 'spell'),end[0] if end else 'not ordered again']+=1
for k,v in S.most_common(): print(v,k)
