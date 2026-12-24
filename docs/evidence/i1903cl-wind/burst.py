"""burst.py DB...: per key, the major cooldowns of the four dealers and the party haste from the first hit to +110 s, seconds after the hit."""
import sqlite3,sys,json
MAJ={107574:"Avatar",227847:"Bladestorm",446035:"Bladestorm",167105:"ColSmash",121471:"ShadowBl",185313:"ShadowDance",280719:"SecretTech",191634:"Stormkeeper",198067:"FireEle",192249:"StormEle",114050:"Ascend",114051:"Ascend",31884:"AvWrath",2825:"BL",32182:"Hero",49028:"DRW",55233:"VampB",48792:"Icebound",384352:"DoomW",384631:"Flagell"}
SN=(241874,241876,241872,241911)
for db in sys.argv[1:]:
    c=sqlite3.connect(f"file:/home/accoleon/wowmidnight-runtime/cache/i1903cl/{db}.sqlite?mode=ro",uri=True); run=c.execute("select max(run_id) from keystone_run").fetchone()[0]; un=dict(c.execute("select id,entry from unit")); print("==",db)
    for K,(kid,i) in enumerate(c.execute("select id,instance_id from keystone_run where run_id=? order by id",(run,)).fetchall(),1):
        mem={g:n[:4] for g,n in c.execute("select guid,name from keystone_member where keystone_run=?",(kid,))}; ids=",".join(map(str,mem))
        t0=min(b for u,b in c.execute("select unit,begin_ms from creature_combat where run_id=? and instance_id=?",(run,i)) if un[u] in SN)
        o={}
        for t,g,p in c.execute(f"select t,guid,payload from event_row where run_id=? and guid in ({ids}) and subsystem='Combat' and feature='cooldown' and type='cast' and t between ? and ?",(run,t0-5000,t0+110000)):
            p=json.loads(p); s=p.get("spell"); o.setdefault((mem[g],MAJ.get(s,p.get("name",s))),[]).append(round((t-t0)/1000))
        print(" key",K," ".join(f"{a}:{b}{v}" for (a,b),v in sorted(o.items(),key=str)))
