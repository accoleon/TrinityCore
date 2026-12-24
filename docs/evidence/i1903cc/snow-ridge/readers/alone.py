from common import *
# at each first Glacial Tomb of an Avatar fight: how many damage dealers stand within 25 yd of the tank, and does the tank die within 20 s
T=defaultdict(lambda:[0,0])
for n,rn in SETS+[(LIVE,int(a)) for a in sys.argv[1:]]:
    L=defaultdict(lambda:[0,0])
    for k in keys(n,rn):
        if not k.snow: continue
        tk=[g for g,(a,r) in k.members.items() if r=='tank'][0]
        for u,b,e in k.q("select unit,begin_ms,coalesce(end_ms,?) from creature_combat c join unit u on u.id=c.unit where c.run_id=? and c.instance_id=? and u.entry=241869 and begin_ms>=?",k.hi,rn,k.inst,k.snow):
            q=k.q("select min(begin_ms) from creature_combat c join unit u on u.id=c.unit where c.run_id=? and c.instance_id=? and u.entry=246591 and begin_ms between ? and ?",rn,k.inst,b,min(e,b+25000))[0][0]
            if not q: continue
            P={}
            for g in k.members:
                p=k.q("select x,y,hp from member_sample where run_id=? and guid=? and t between ? and ? order by abs(t-?) limit 1",rn,g,q-1500,q+1500,q)
                if p: P[g]=p[0]
            if tk not in P: continue
            near=sum(1 for g in P if k.members[g][1]=='dps' and ((P[g][0]-P[tk][0])**2+(P[g][1]-P[tk][1])**2)**.5/100<=25)
            dead=k.q("select count(*) from damage_taken where run_id=? and guid=? and killed=1 and t between ? and ?",rn,tk,q-500,q+20000)[0][0]>0
            c='2 or 3 near' if near>=2 else '0 or 1 near'
            L[c][0]+=1; L[c][1]+=dead; T[c][0]+=1; T[c][1]+=dead
    print(n[-6:],rn,dict(L))
print('all',dict(T))
