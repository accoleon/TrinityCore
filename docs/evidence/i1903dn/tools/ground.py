# Per copy: what Rotten Ground takes from the tank and the others, the tank's deaths, and its stand steps by result.
import sqlite3,sys,json
from collections import Counter
hi=int(sys.argv[1])*1000
for db in sys.argv[2:]:
    q=sqlite3.connect(f"file:{db}?mode=ro",uri=True); Q=lambda s,*a:q.execute(s,a).fetchall(); T=[];O=[];K=[];C=Counter();n=0;tot=[]
    for kr,inst,s0 in Q("select id,instance_id,started_ms from keystone_run order by id"):
        R=dict(Q("select guid,role from keystone_member where keystone_run=?",kr)); n+=1
        for g,r in R.items():
            v=Q("select sum(case when spell=1297701 then health_removed+absorbed else 0 end),sum(health_removed) from damage_taken where guid=? and t between ? and ?",g,s0,s0+hi)[0]
            (T if r=='tank' else O).append((v[0] or 0)/1e6)
            if r=='tank':
                tot.append((v[1] or 0)/1e6); p=None;k=0
                for hp, in Q("select hp from member_sample where guid=? and t between ? and ? order by t",g,s0,s0+hi): k+=bool(p and hp==0); p=hp
                K.append(k)
                C.update(json.loads(z)['result'] for z, in Q("select payload from event_row where feature='pull' and type='stand' and guid=? and t between ? and ?",g,s0,s0+hi))
    print(db.split('/')[-1],"copies",n,"| spell 1297701 on the tank M per copy",[round(x,1) for x in T],"others sum",round(sum(O)/n,1),"| tank damage taken M",[round(x) for x in tot],"| tank deaths",K,"|",{k:round(v/n,1) for k,v in C.items() if k in('ground_on','ground_step','stack_blocked','step_cut','stack_end')})
