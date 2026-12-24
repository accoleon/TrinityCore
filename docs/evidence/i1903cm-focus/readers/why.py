import sqlite3,collections,json,sys
q=sqlite3.connect(f"file:{sys.argv[1]}?mode=ro",uri=True); R=int(sys.argv[2]) if sys.argv[2]!="last" else q.execute("select max(run_id) from keystone_run").fetchone()[0]
un=dict(q.execute("select id,entry from unit"))
N={241869:"Avatar",241911:"Terra",241872:"Mauler",241874:"Frostfang",241876:"Revenant",246591:"Tomb"}
tot=collections.Counter(); rs=collections.defaultdict(collections.Counter); hold=collections.Counter(); mem_t=collections.defaultdict(collections.Counter); left=collections.Counter()
import re
for kid,i,s in q.execute("select id,instance_id,started_ms from keystone_run where run_id=?",(R,)).fetchall():
    mem=dict(q.execute("select guid,substr(name,1,5) from keystone_member where keystone_run=? and role not in('tank','healer')",(kid,)))
    L=collections.defaultdict(list)
    for t,u in q.execute("select t,target from damage_done where run_id=? and instance_id=?",(R,i)):
        if un.get(u)==241869: L[u].append(t)
    W=[(min(v),max(v)) for v in L.values()]
    inw=lambda t:any(a<=t<=b for a,b in W)
    cur={}
    for t,g,p in q.execute("select t,guid,payload from event_row where run_id=? and instance_id=? and feature='target' and type='assist' order by t,id",(R,i)):
        if g not in mem: continue
        d=json.loads(p)
        if d['what']=='attack':
            r=(d.get('aided') if d.get('aided') in('held_spot','set_aside','chain_gather','chain_pull') else '')+'|'+re.sub(r"\d+","#",d['reason'])[:60]
            r=re.sub(r"\('.*","",r)
            cur[g]=(t,N.get(d['entry'],d['target'] if inw(t) else '?'),r)
        else:
            if g in cur and inw(t):
                a,n,r=cur.pop(g); rs[r][n]+=t-a; mem_t[mem[g]][n]+=t-a
                if n=="Avatar": left[re.sub(r"\(entry.*?\)","",re.sub(r"\d+ ","# ",d['reason']))[:75]]+=1
for r,c in sorted(rs.items(),key=lambda x:-sum(x[1].values()))[:14]:
    n=sum(c.values()); print(f"{n/1000:7.0f}s {r:75s}",{k:f"{v/1000:.0f}" for k,v in c.most_common(6)})
for m,c in mem_t.items(): n=sum(c.values()); print(m,round(n/1000),{k:f"{100*v/n:.0f}%" for k,v in c.most_common(7)})
print("Avatar left because:"); 
for k,v in left.most_common(22): print("  ",v,k)
