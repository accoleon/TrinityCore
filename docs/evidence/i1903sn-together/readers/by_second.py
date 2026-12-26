import sys; sys.path.insert(0,sys.argv[0].rsplit('/',1)[0]); from lib import *
# ev.py DB kid from to : per second: hp, distance to tank, attackers in fight
db=op(sys.argv[1]); R,K=keys(db); kid,a,b=int(sys.argv[2]),float(sys.argv[3]),float(sys.argv[4])
_,inst,st,route,lvl,M=[x for x in K if x[0]==kid][0]; U={i:(l,n) for i,l,n in db.execute("select id,low,name from unit")}
T=next(g for g in M if M[g][1]=='tank'); q=",".join(map(str,M)); P=C.defaultdict(dict)
for t,g,x,y,hp,mx,f in db.execute(f"select t,guid,x,y,hp,max_hp,flags from member_sample where run_id=? and guid in ({q}) and t between ? and ?",(R,st+a*1000,st+b*1000)): P[(t-st)//1000][g]=(x/100,y/100,100*hp//max(1,mx),f)
cb=[(U[u][1],(x-st)/1000,(y-st)/1000 if y else 1e9,sx,sy,by) for u,x,y,sx,sy,by in db.execute("select unit,begin_ms,end_ms,begin_x,begin_y,end_by from creature_combat where run_id=? and instance_id=? and begin_ms>=? order by begin_ms",(R,inst,st))]
for n,x,y,sx,sy,by in cb:
    if x<b and y>a: print(f'   fights {n} {x:.1f}-{y:.1f} from ({sx:.0f},{sy:.0f}) {by}')
for s in sorted(P):
    print(s,sum(x<=s<y for _,x,y,*_ in cb),' '.join(f"{M[g][1][:1]}{M[g][2]}:{v[2]}%@{math.dist(v[:2],P[s][T][:2]) if T in P[s] else -1:.0f}" for g,v in sorted(P[s].items())), 'tank(%.0f,%.0f)'%P[s][T][:2] if T in P[s] else '')
w=C.defaultdict(C.Counter)
for t,g,s,sp,h,ab,k in db.execute(f"select t,guid,source,spell,health_removed,absorbed,killed from damage_taken where run_id=? and guid in ({q}) and t between ? and ?",(R,st+a*1000,st+b*1000)):
    w[g][(U.get(s,(0,'?'))[1],sp)]+=(h or 0)+(ab or 0)
    if k: print('KILL',(t-st)/1000,M[g][1:],U.get(s),sp,h)
for g in w: print(M[g][1:],[(k,round(v/1e6,2)) for k,v in w[g].most_common(5)])
