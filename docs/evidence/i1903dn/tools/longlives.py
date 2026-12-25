# For each Effigy that lived --min seconds: its distance to the stand, to the pack's centre and to each dealer at 2-12 s, and the damage a second it took by member, beside what the party dealt.
import sqlite3,sys,math,statistics as st
S={71:'Arms',261:'Subt',577:'Havoc',251:'Frost',70:'Ret',103:'Feral',260:'Outlaw',250:'BLOOD',104:'GUARD',268:'BREW',262:'Ele',105:'rdru',264:'rsham',65:'hpal'}
lo=float(sys.argv[1]); hi=int(sys.argv[2])*1000
for db in sys.argv[3:]:
    q=sqlite3.connect(f"file:{db}?mode=ro",uri=True); Q=lambda s,*a:q.execute(s,a).fetchall(); print("==",db); near=[];far=[]
    for kr,inst,s0,route in Q("select id,instance_id,started_ms,route from keystone_run order by route,id"):
        M=dict(Q("select guid,spec from keystone_member where keystone_run=?",kr)); R=dict(Q("select guid,role from keystone_member where keystone_run=?",kr)); mem=','.join(map(str,M))
        for x, in Q("select id from unit where entry=245567"):
            a,b=Q("select min(t),max(t) from creature_sample where instance_id=? and unit=? and hp>0 and t between ? and ?",inst,x,s0,s0+hi)[0]
            if not a: continue
            ex,ey=Q("select x,y from creature_sample where instance_id=? and unit=? limit 1",inst,x)[0]; L=(b-a)/1000
            D={g:[math.hypot(px-ex,py-ey)/100 for px,py in Q("select x,y from member_sample where guid=? and hp>0 and t between ? and ?",g,a+2000,min(b,a+12000))] for g in M}
            tk=[g for g in M if R[g]=='tank'][0]
            P=Q("select x,y from creature_sample where instance_id=? and unit<>? and hp>0 and t between ? and ?",inst,x,a+3000,min(b,a+8000))
            inn=sum(math.hypot(px-ex,py-ey)<=800 for px,py in P)/max(1,len(P))
            hit=Q(f"select sum(amount) from damage_done where target=? and guid in ({mem})",x)[0][0] or 0; al=Q(f"select sum(amount) from damage_done where guid in ({mem}) and t between ? and ?",a,b)[0][0] or 0
            if D[tk]: (near if st.median(D[tk])<=5 else far).append(L)
            if L>=lo: print(f"  i{inst} {route[-8:]} {(a-s0)/1000:.0f}s life {L:.0f} | tank {st.median(D[tk]) if D[tk] else -1:.0f} yd, pack within 8 yd {inn:.0%} | "+" ".join(f"{S.get(M[g])} {st.median(D[g]):.0f}" for g in M if g!=tk and D[g])+f" | on it {hit/max(1,b-a):.0f}k/s of the party's {al/max(1,b-a):.0f}k/s")
    m=lambda l:(len(l),round(st.median(l),1) if l else None,max(l or [0])); print("  tank within 5 yd in seconds 2-12: n, median life, longest",m(near),"; farther",m(far))
