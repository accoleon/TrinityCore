# share of the dealers' auto attacks/casts after their first strike_order row that hit the order's creature, by route+spec, and what else was hit and why
import sqlite3,json,sys
from collections import Counter,defaultdict
q=sqlite3.connect(sys.argv[1]); U={i:(e,l) for i,e,l in q.execute("select id,entry,low from unit")}
N={241808:'M',241813:'G',241814:'T',241816:'S',241809:'Y',245855:'Spirit',245567:'Effigy'}
res=defaultdict(Counter); why=defaultdict(Counter)
for k,inst,route,s in q.execute("select id,instance_id,route,started_ms from keystone_run"):
    prio=[(t,json.loads(p)) for t,p in q.execute("select t,payload from event_row where type='priority_enemy' and instance_id=? order by t",(inst,))]
    for g,name,spec in q.execute("select guid,name,spec from keystone_member where keystone_run=?",(k,)).fetchall():
        o=[(t,d) for t,d in ((t,json.loads(p)) for t,p in q.execute("select t,payload from event_row where type='strike_order' order by t")) if d['member']==name and d['instance_id']==inst]
        if not o: continue
        for t,u in q.execute("select t,target from damage_white where guid=? and t between ? and ?",(g,o[0][0]+2500,s+130000)):
            cur=[d for a,d in o if a<=t-1500][-1]; e,l=U[u]
            hit='order' if l==cur['guid'] else 'same kind' if e==cur['entry'] else f"{N.get(cur['entry'])}->{N.get(e,e)}"
            res[(route,spec)][hit]+=1
for k,c in sorted(res.items()): n=sum(c.values()); print(k,n,', '.join(f"{a} {100*b//n}%" for a,b in c.most_common(9)))
