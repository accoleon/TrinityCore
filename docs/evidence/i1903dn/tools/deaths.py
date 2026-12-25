# The first deaths of each copy: who, the last hits, distances to the tank/healer, the tank's stand rows before it.
import sqlite3,sys,json,math
from collections import Counter,defaultdict
S={71:'Arms',261:'Subt',577:'Havoc',251:'Frost',70:'Ret',103:'Feral',260:'Outlaw',250:'BLOOD',104:'GUARD',268:'BREW',262:'Ele',105:'rdru',264:'rsham',65:'hpal'}
for db in sys.argv[2:]:
    q=sqlite3.connect(f"file:{db}?mode=ro",uri=True); Q=lambda s,*a:q.execute(s,a).fetchall(); print("==",db)
    for kr,inst,s0,route in Q("select id,instance_id,started_ms,route from keystone_run order by route,id"):
        M=dict(Q("select guid,spec from keystone_member where keystone_run=?",kr)); R=dict(Q("select guid,role from keystone_member where keystone_run=?",kr)); D=[]
        for g in M:
            p=None
            for t,hp in Q("select t,hp from member_sample where guid=? and t between ? and ? order by t",g,s0,s0+int(sys.argv[1])*1000):
                if p and hp==0: D.append((t,g))
                p=hp
        D.sort()
        for t,g in D[:2]:
            pos={h:(Q("select x,y,hp,max_hp from member_sample where guid=? and t<=? order by t desc limit 1",h,t-1200) or [(0,0,0,1)])[0] for h in M}
            tank=[h for h in M if R[h]=='tank'][0]; heal=[h for h in M if R[h]=='healer'][0]
            d=lambda a,b:round(math.hypot(pos[a][0]-pos[b][0],pos[a][1]-pos[b][1])/100)
            C=defaultdict(int)
            for sp,n,am in Q("select d.spell,u.name,d.health_removed from damage_taken d left join unit u on u.id=d.source where d.guid=? and d.t between ? and ?",g,t-4000,t+200): C[(n,sp)]+=am or 0
            st=Counter(json.loads(p)['result'] for p, in Q("select payload from event_row where feature='pull' and type='stand' and guid=? and t between ? and ?",tank,t-10000,t))
            hl=sum(z or 0 for z, in Q("select effective from heal_done where guid=? and t between ? and ?",heal,t-6000,t))
            print(f"i{inst} {route[-8:]} {(t-s0)/1000:.0f}s {S.get(M[g])} | to tank {d(g,tank)} healer {d(g,heal)}; tank-healer {d(tank,heal)} | healer 6 s {hl/1e6:.1f}M max hp {pos[g][3]/1e6:.2f}M | "+", ".join(f"{n}:{sp} {a/1e6:.2f}" for (n,sp),a in sorted(C.items(),key=lambda z:-z[1])[:4])+f" | stand {dict(st)}")
