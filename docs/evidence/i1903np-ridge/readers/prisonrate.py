# while a dealer's open target order is a prison: the share of its damage that goes into prisons, by spec. usage: prisonrate.py DB RUN
import sys,sqlite3,json,collections as C
d=sqlite3.connect(f"file:{sys.argv[1]}?mode=ro",uri=True); run=int(sys.argv[2]); A=C.defaultdict(lambda:[0,0,0.])
for i,kr in d.execute("select instance_id,id from keystone_run where run_id=?",(run,)).fetchall():
    M=dict(d.execute("select guid,spec from keystone_member where keystone_run=?",(kr,)).fetchall()); O={}
    for t,g,p in d.execute("select t,guid,payload from event_row where run_id=? and instance_id=? and type='order' and payload like '%\"kind\":\"target\"%' and payload like '%Glacial Tomb%' order by t",(run,i)).fetchall():
        j=json.loads(p)
        if j['state']=='accepted': O[j['order_id']]=t
        elif j['state'] in('landed','cancelled','missed','expired','refused') and j['order_id'] in O:
            a=O.pop(j['order_id'])
            if t-a<500 or t-a>20000: continue
            for e,s in d.execute("select u.entry=246591,sum(dd.amount) from damage_done dd join unit u on u.id=dd.target where dd.run_id=? and dd.instance_id=? and dd.guid=? and dd.t between ? and ? group by 1",(run,i,g,a,t)): A[M.get(g)][e]+=s
            A[M.get(g)][2]+=(t-a)/1000
for s,(o,p,z) in A.items():
    if z>10: print(f"spec {s}: {z:.0f} s ordered on prisons, {p/z/1e3:.0f}k/s into prisons, {o/z/1e3:.0f}k/s into others, share {p/max(1,o+p):.2f}")
