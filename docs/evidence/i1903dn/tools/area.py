# Per Effigy that lived --min seconds: distance of the tank and each dealer, and which abilities struck three or more others at once but not it.
import sqlite3,sys,math,statistics as st
from collections import defaultdict
S={71:'Arms',261:'Subt',577:'Havoc',251:'Frost',70:'Ret',103:'Feral',260:'Outlaw',250:'BLOOD',104:'GUARD',268:'BREW',262:'Ele',105:'rdru',264:'rsham',65:'hpal'}
MIN=float(sys.argv[1])
for db in sys.argv[2:]:
    q=sqlite3.connect(f"file:{db}?mode=ro",uri=True); Q=lambda s,*a:q.execute(s,a).fetchall(); print("==",db)
    near=defaultdict(lambda:[0,0,0]); 
    for kr,inst,s0,route in Q("select id,instance_id,started_ms,route from keystone_run order by route,id"):
        M=Q("select guid,spec from keystone_member where keystone_run=?",kr)
        for x, in Q("select id from unit where entry=245567"):
            a,b=Q("select min(t),max(t) from creature_sample where instance_id=? and unit=? and t>?",inst,x,s0)[0]
            if not a or b-a<MIN*1000: continue
            ex,ey=Q("select x,y from creature_sample where instance_id=? and unit=? and t=?",inst,x,a)[0]
            out=[]
            for g,sp in M:
                ds=[math.hypot(px-ex,py-ey)/100 for px,py,h in Q("select x,y,hp from member_sample where guid=? and t between ? and ?",g,a,b) if h]
                H=defaultdict(set)
                for t,s,tg,x1,y1 in Q("select t,spell,target,x,y from damage_done where guid=? and t between ? and ? and kind=1",g,a,b): H[(t//60,s)].add(tg)
                D=defaultdict(lambda:[0,0])
                for (t,s),T in H.items():
                    if len(T)>=3: D[s][0]+=1; D[s][1]+=x in T
                miss=sorted(((n,h,s) for s,(n,h) in D.items() if n>=2),reverse=True)[:4]
                if ds: out.append(f"{S.get(sp,sp)} {st.median(ds):.0f}y(min {min(ds):.0f}) "+",".join(f"{s}:{h}/{n}" for n,h,s in miss))
            print(f"i{inst} {route[-8:]} {(a-s0)/1000:.0f}s +{(b-a)/1000:.0f} | "+" | ".join(out))
