exec(open("/tmp/nf/tl.py").read().split('if __name__')[0])
import bisect,math
db=sys.argv[1]; keys=sys.argv[2].split(","); lo,hi=int(sys.argv[3]),int(sys.argv[4])
O=m.Ours("/tmp/nf/"+db)
for k in keys:
    P=O.parties(20,{k})[0];c=m.our_gather_chains(P,8)[0];e=P.chains()[c];s0=e["stand"] or e["begin"]+30000
    role={mm["spec_id"]:g for g,mm in P.members.items()}; tank=P.tank(); rog=role[261]
    def smp(g): return O.q("select t,x/100.0,y/100.0,target from member_sample where guid=? and run_id=? and t between ? and ? order by t",g,P.run,s0+lo*1000-1500,s0+hi*1000+1500)
    T,R=smp(tank),smp(rog)
    cr=defaultdict(list)
    ccols=[x[1] for x in O.q("pragma table_info(creature_sample)")]
    fights=O.q("select unit,begin_ms,end_ms from creature_combat where instance_id=? and run_id=? and begin_ms<? and coalesce(end_ms,9e15)>?",P.instance,P.run,s0+hi*1000,s0+lo*1000)
    for u,t,x,y,hp in O.q("select unit,t,x/100.0,y/100.0,hp from creature_sample where instance_id=? and run_id=? and t between ? and ? order by t",P.instance,P.run,s0+lo*1000-1500,s0+hi*1000+1500): cr[u].append((t,x,y,hp))
    def at(L,t):
        i=bisect.bisect_left(L,(t,)); b=[L[j] for j in(i-1,i) if 0<=j<len(L) and abs(L[j][0]-t)<=1500]
        return min(b,key=lambda r:abs(r[0]-t)) if b else None
    print("##",k,"stand",(s0-P.start)/1000)
    row=[]
    for s in range(lo,hi,2):
        t=s0+s*1000; a,b=at(T,t),at(R,t)
        if not a or not b: row.append(f"{s}:?"); continue
        liv=[]
        for u,bg,en in fights:
            if bg<=t and (en is None or en>t):
                z=at(cr[u],t)
                if z and z[3]: liv.append(z)
        d=lambda p,q:math.hypot(p[1]-q[1],p[2]-q[2])
        row.append(f"{s}: {len(liv)}f {sum(d(z,a)<=8 for z in liv)}T {sum(d(z,b)<=10 for z in liv)}R {d(a,b):.0f}y")
    print(" | ".join(row))
