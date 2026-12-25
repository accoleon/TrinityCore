"""One landing of Glacial Tomb: where the members stand, what each strikes a second. tombs.py DB RUN SUFFIX FROM TO"""
import sys,sqlite3,math
from collections import Counter,defaultdict
db,run,suf,a,b=sys.argv[1],int(sys.argv[2]),sys.argv[3],float(sys.argv[4]),float(sys.argv[5])
c=sqlite3.connect(f'file:{db}?mode=ro',uri=True)
for k,inst,s in c.execute("select id,instance_id,started_ms from keystone_run where run_id=?",(run,)).fetchall():
    M={g:(n,sp,r) for g,n,sp,r in c.execute("select guid,name,spec,role from keystone_member where keystone_run=?",(k,))}
    if any(v[0].endswith(suf) for v in M.values()): break
T=next(g for g,v in M.items() if v[2]=='tank'); lo,hi=s+int(a*1000),s+int(b*1000)
pos=defaultdict(dict)
for t,g,x,y,hp,mx in c.execute("select t,guid,x/100.0,y/100.0,hp,max_hp from member_sample where run_id=? and instance_id=? and t between ? and ?",(run,inst,lo,hi)): pos[int((t-s)/1000)][g]=(x,y,100*hp//max(mx,1))
hit=defaultdict(Counter)
for t,g,am,n in c.execute("select d.t,d.guid,d.amount,u.name from damage_done d join unit u on u.id=d.target where run_id=? and instance_id=? and t between ? and ?",(run,inst,lo,hi)): hit[int((t-s)/1000)][(g,n)]+=am
jail={g:sorted((t-s)/1000 for t, in c.execute("select t from damage_taken where run_id=? and guid=? and spell=1241464 and t between ? and ?",(run,g,lo,hi))) for g in M}
print({M[g][1]:[round(x,1) for x in v] for g,v in jail.items()})
for u in range(int(a),int(b)):
    p=pos.get(u,{}); q=p.get(T)
    print(u,'|',' '.join(f"{M[g][1]}:{v[2]}%"+(f"@{math.dist(v[:2],q[:2]):.0f}yd" if q else '') for g,v in p.items()),'|',' ; '.join(f"{M[g][1] if g in M else g}>{n} {v//1000}k" for (g,n),v in hit[u].most_common(7) if g in M))
