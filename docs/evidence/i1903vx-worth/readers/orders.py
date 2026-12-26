"""orders.py FILE.sqlite...: the end of every external order: state, reason, by spell; for those accepted and not fired: the time they stood, whether the member died within 6 s."""
import sqlite3,json,sys,collections as C
T=C.Counter(); D=C.Counter(); X=[]
for f in sys.argv[1:]:
    c=sqlite3.connect(f); O={}; nm=dict(c.execute('select name,guid from keystone_member')); inst={}
    for q,i in c.execute('select id,instance_id from keystone_run').fetchall():
        for g, in c.execute('select guid from keystone_member where keystone_run=?',(q,)): inst[g]=i
    z=dict(c.execute('select instance_id,started_ms from keystone_run')); kill=C.defaultdict(list)
    for g,t in c.execute('select guid,t from damage_taken where killed>0'): kill[g].append(t)
    for t,g,p in c.execute("select t,guid,payload from event_row where type='order' and payload like '%\"kind\":\"external\"%' order by t"):
        j=json.loads(p); O.setdefault((g,j['order_id'],inst.get(g)),[]).append((t,j))
    for (g,o,i),v in O.items():
        t,j=v[-1]; st=[x[1]['state'] for x in v]
        if j['reason']=='own': continue
        tg=j.get('target_guid'); d=[x-v[0][0] for x in kill.get(tg,[]) if 0<=x-v[0][0]<=6000]
        how='fired' if 'fired' in st else j['state']+' '+j['reason']; T[j['spell_name'],how]+=1
        if d: D[j['spell_name'],how]+=1
        if d and how!='fired': X.append((f[:2],i,round((v[0][0]-z[i])/1000,1),j['spell_name'],j['target'],how,'stood %d ms'%(t-v[0][0]),'dead +%.1f'%(d[0]/1000),'need',j['need']))
for k in sorted(T): print(k,T[k],'died within 6 s',D[k])
for x in X: print(*x)
