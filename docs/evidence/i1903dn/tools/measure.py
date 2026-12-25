# Seconds 0..--until per party copy: Effigy lives, first hits of the ordered members, casts, stacks, Spirit, damage, deaths. python3 measure.py UNTIL DB... [-v]
import sqlite3,sys,json,statistics as st
from collections import defaultdict
v='-v' in sys.argv; a=[x for x in sys.argv[1:] if x!='-v']; HI=int(a[0])*1000
S={71:'Arms',261:'Subt',577:'Havoc',251:'Frost',70:'Ret',103:'Feral',260:'Outlaw',250:'BLOOD',104:'GUARD',268:'BREW',262:'Ele',105:'rdru',264:'rsham',65:'hpal'}
md=lambda l:round(st.median(l),1) if l else None
for db in a[1:]:
    q=sqlite3.connect(f"file:{db}?mode=ro",uri=True); Q=lambda s,*p:q.execute(s,p).fetchall(); print("==",db)
    R=defaultdict(list); allL=[]; allF=[]; nobody=0
    for kr,inst,s0,route in Q("select id,instance_id,started_ms,route from keystone_run order by route,id"):
        s1=s0+HI; M=dict(Q("select guid,spec from keystone_member where keystone_run=?",kr)); mem=','.join(map(str,M))
        full={g:Q("select max(max_hp) from member_sample where guid=? and t between ? and ?",g,s0,s1)[0][0] or 1 for g in M}
        low=min((Q("select min(max_hp) from member_sample where guid=? and hp>0 and t between ? and ?",g,s0,s1)[0][0] or full[g])/full[g] for g in M)
        dead=0
        for g in M:
            p=None
            for hp, in Q("select hp from member_sample where guid=? and t between ? and ? order by t",g,s0,s1):
                dead+=p is not None and p>0 and hp==0; p=hp
        dmg=Q(f"select sum(amount) from damage_done where guid in ({mem}) and t between ? and ?",s0,s1)[0][0] or 0
        stacks=round(max([json.loads(p).get('lowered_pct') or 0 for p, in Q(f"select payload from event_row where type='order' and guid in ({mem}) and t between ? and ? and payload like '%\"kind\":\"dispel\"%' and payload like '%\"aura\":1238801,%'",s0,s1)] or [0])/15)
        O=[(t,g,json.loads(p)) for t,g,p in Q(f"select t,guid,payload from event_row where type='order' and guid in ({mem}) and t between ? and ? and payload like '%\"target_entry\":245567%'",s0,s1)]
        EC=Q("select t,payload from event_row where type='enemy_cast' and feature='timeline' and json_extract(payload,'$.instance_id')=? and t between ? and ? and payload like '%\"spell\":1238801,%'",inst,s0,s1)
        L=[]
        for x,lo in Q("select id,low from unit where entry=245567"):
            b0,b1=Q("select min(t),max(t) from creature_sample where instance_id=? and unit=? and hp>0 and t between ? and ?",inst,x,s0,s1)[0]
            if not b0: continue
            hits=Q(f"select t,guid,amount from damage_done where target=? and guid in ({mem}) and t between ? and ? order by t",x,b0-500,b1+1500)
            who=defaultdict(int)
            for t,g,am in hits: who[S.get(M[g],M[g])]+=am
            oo=[(t,g) for t,g,d in O if d.get('target_guid')==lo and d['state']=='issued' and b0-1500<=t<=b1+500]
            fo=min((t for t,g in oo),default=None); og={g:min(t for t,h in oo if h==g) for _,g in oo}
            fh=min((t for t,g,am in hits if g in og and t>=og[g]),default=None)
            cut=b1>=s1-1500; sp=Q("select max(t) from creature_sample c join unit u on u.id=c.unit where u.entry=245855 and c.instance_id=? and c.hp>0 and c.t between ? and ?",inst,b0-600,s1)[0][0]
            withS=sp and abs(sp-b1)<1200
            h=(hits[-1][0]-hits[0][0])/1000 if hits else None
            casts=sum(1 for t,p in EC if json.loads(p).get('caster_guid')==lo)
            L.append(((b1-b0)/1000,casts,cut)); R[route,'life'].append((b1-b0)/1000); R[route,'casts'].append(casts); allL.append((b1-b0)/1000)
            if fh: allF.append((fh-b0)/1000)
            nobody+=fo is None
            if v: print(f"  i{inst} {route[-8:]} {(b0-s0)/1000:.0f}s life {(b1-b0)/1000:.1f} hits {h} casts {casts} order {None if fo is None else round((fo-b0)/1000,1)} ({len(og)}) first ordered hit {None if fh is None else round((fh-b0)/1000,1)}{' with Spirit' if withS else ''}{' cut' if cut else ''} | "+" ".join(f"{k} {n/1e6:.1f}" for k,n in sorted(who.items(),key=lambda z:-z[1])[:5]))
        sd=Q(f"select sum(d.amount),min(d.t),max(d.t) from damage_done d join unit u on u.id=d.target where u.entry=245855 and d.guid in ({mem}) and d.t between ? and ?",s0,s1)[0]
        R[route,'n'].append((dead,round(low,2),stacks,round(dmg/1e6),round((sd[0] or 0)/1e6),round(((sd[2] or 0)-(sd[1] or 0))/1000),max([l[0] for l in L] or [0]),sum(l[1] for l in L)))
    for route in sorted({k[0] for k in R}):
        n=R[route,'n']; c=lambda i:[z[i] for z in n]
        l=R[route,'life']; print(f"{route[-8:]} copies {len(n)} effigies {len(l)} life med {md(l)} max {max(l or [0]):.0f} casts {c(7)} | deaths {c(0)} wipes {sum(d>=5 for d in c(0))} | lowest max health {c(1)} stacks {c(2)} | party dmg M {c(3)} | Spirit dmg M {c(4)} over s {c(5)}")
    print(f"all: {len(allL)} lives med {md(allL)} over 17 s {sum(x>17 for x in allL)}; landing to first ordered hit n {len(allF)} med {md(allF)} max {max(allF or [0]):.1f}; never ordered {nobody}")
