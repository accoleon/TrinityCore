"""ourwind.py DB...: per key, around the first snow-field gather: wind, the chain rows, and what the tank does."""
import sqlite3,sys,json
SN=(241874,241876,241872,241911); C="/home/accoleon/wowmidnight-runtime/cache/i1903cl/"
for db in sys.argv[1:]:
    c=sqlite3.connect(f"file:{C}{db}.sqlite?mode=ro",uri=True); run=c.execute("select max(run_id) from keystone_run").fetchone()[0]; un=dict(c.execute("select id,entry from unit"))
    for K,(kid,i,s) in enumerate(c.execute("select id,instance_id,started_ms from keystone_run where run_id=? order by id",(run,)).fetchall(),1):
        mem={g:(n[:4],r) for g,n,r in c.execute("select guid,name,role from keystone_member where keystone_run=?",(kid,))}; tk=[g for g in mem if "ank" in mem[g][1]][0]; ids=",".join(map(str,mem))
        cc=sorted((b,e or 1<<60) for u,b,e in c.execute("select unit,begin_ms,end_ms from creature_combat where run_id=? and instance_id=?",(run,i)) if un[u] in SN)
        if not cc: continue
        t0=cc[0][0]; T=lambda t:(t-t0)/1000
        print(f"== {db} key {K} t0 {(t0-s)/1000:.0f} joins {[round(T(b)) for b,e in cc if T(b)<150]}")
        for t,g,sp,p,ty in c.execute(f"select t,guid,feature,payload,type from event_row where run_id=? and (guid in ({ids})) and t between ? and ? and subsystem in ('Group','Dungeon') and feature in ('pull','shelter') order by t,id",(run,t0-3000,t0+100000)):
            p=json.loads(p); r=p.get("result")
            if sp=="shelter" and ty=="phase": print(f"   {T(t):+6.1f} shelter {r} {p.get('phase')} wind {p.get('until_wind_ms',p.get('ms_until_wind'))}")
            if sp=="pull" and ty=="chain" and g==tk and r not in("member_wait","draw_gap"): print(f"   {T(t):+6.1f} {r} {p.get('why','')} "+" ".join(f"{k}={p[k] if not isinstance(p[k],float) else round(p[k],1)}" for k in p if k not in("group","instance_id","result","why","chain","tried","seconds")) [:210])
        for d in range(0,100,6):
            a=c.execute("select x/100.0,y/100.0,100.0*hp/max_hp from member_sample where run_id=? and guid=? and t<=? order by t desc limit 1",(run,tk,t0+d*1000)).fetchone(); print(f"   {d:+d}:({a[0]:.0f},{a[1]:.0f}) {a[2]:.0f}% n{sum(b<=t0+d*1000<e for b,e in cc)}",end="")
        print()
