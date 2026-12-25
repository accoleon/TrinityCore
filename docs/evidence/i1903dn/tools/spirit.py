# The first Spirit of Hunger 245855 of each copy: seconds from the party's first hit on it to its death, and the deaths of members while it lived / after.
import sqlite3,sys,statistics as st
from collections import defaultdict
hi=int(sys.argv[1])*1000
for db in sys.argv[2:]:
    q=sqlite3.connect(f"file:{db}?mode=ro",uri=True); Q=lambda s,*a:q.execute(s,a).fetchall(); R=defaultdict(list)
    for kr,inst,s0,route in Q("select id,instance_id,started_ms,route from keystone_run order by route,id"):
        mem=[g for g, in Q("select guid from keystone_member where keystone_run=?",kr)]; m=','.join(map(str,mem)); best=None
        for u, in Q("select id from unit where entry=245855"):
            h=Q(f"select min(t),max(t),sum(amount) from damage_done where target=? and guid in ({m}) and t between ? and ?",u,s0,s0+hi)[0]
            if h[0] and h[2]>2e6 and (best is None or h[0]<best[0]):
                l=Q("select hp from creature_sample where instance_id=? and unit=? and t between ? and ? order by t desc limit 1",inst,u,s0,s0+hi)
                best=(h[0],h[1],u,l and l[0][0])
        D=[]
        for g in mem:
            p=None
            for t,hp in Q("select t,hp from member_sample where guid=? and t between ? and ? order by t",g,s0,s0+hi):
                if p and hp==0: D.append(t)
                p=hp
        if best: R[route[-8:]].append(((best[1]-best[0])/1000,(best[1]-s0)/1000,sum(t<=best[1] for t in D),sum(t>best[1] for t in D)))
    print("==",db)
    for r,l in R.items(): print("  ",r,"life s",[round(z[0]) for z in l],"dead at s",[round(z[1]) for z in l],"member deaths before/after its end",[(z[2],z[3]) for z in l])
