"""ourtaken.py DB...: the tank's damage taken in the first 50 s of the snow field, % of its maximum health by spell, and its defensive auras' spans."""
import sqlite3,sys,collections,statistics as st
SN=(241874,241876,241872,241911); D={55233:"VampB",81256:"DRW",48792:"Icebound",49039:"Lichborne",48707:"AMS",1252825:"WIND"}
for db in sys.argv[1:]:
    c=sqlite3.connect(f"file:/home/accoleon/wowmidnight-runtime/cache/i1903cl/{db}.sqlite?mode=ro",uri=True); run=c.execute("select max(run_id) from keystone_run").fetchone()[0]; un=dict(c.execute("select id,entry from unit")); print("==",db)
    for K,(kid,i) in enumerate(c.execute("select id,instance_id from keystone_run where run_id=? order by id",(run,)).fetchall(),1):
        tk=c.execute("select guid from keystone_member where keystone_run=? and role like '%ank%'",(kid,)).fetchone()[0]
        t0=min(b for u,b in c.execute("select unit,begin_ms from creature_combat where run_id=? and instance_id=?",(run,i)) if un[u] in SN)
        mh=st.median(x[0] for x in c.execute("select max_hp from member_sample where run_id=? and guid=? and t between ? and ?",(run,tk,t0,t0+50000)))
        n=collections.Counter()
        for sp,h in c.execute("select spell,health_removed from damage_taken where run_id=? and guid=? and t between ? and ?",(run,tk,t0,t0+50000)): n["melee" if not sp else sp]+=h or 0
        sp=collections.defaultdict(list)
        for s,w,t in c.execute("select spell,what,t from member_aura where run_id=? and guid=? and t between ? and ? order by id",(run,tk,t0-5000,t0+60000)):
            if s in D and w in(0,2): sp[D[s]].append(("+" if w==0 else "-")+str(round((t-t0)/1000)))
        print(" key",K,f"max {mh/1e3:.0f}k",{k:round(100*v/mh) for k,v in n.most_common(5)},dict(sp))
