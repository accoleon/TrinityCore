"""dips.py DB...: every tank_health stop of a snow-field draw: what struck the tank in the 8 s before, its health a second, the healing it got, its defensives, what the party had ready."""
import sqlite3,sys,json,collections
from subprocess import run as sh
C="/home/accoleon/wowmidnight-runtime/cache/i1903cl/"; N={}
def name(s):
    if s not in N:
        o=sh(["/home/accoleon/wowmidnight/dev-tools/wowdb2/bin/wowdb2","get","SpellName","--id",str(s)],capture_output=True,text=True).stdout
        import re; m=re.search(r"Name_lang\W+([^\"\n|]+)",o); N[s]=m.group(1).strip() if m else str(s)
    return f"{N[s]} {s}"
SN=(241874,241876,241872,241911)
for db in sys.argv[1:]:
    c=sqlite3.connect(f"file:{C}{db}.sqlite?mode=ro",uri=True); run=c.execute("select max(run_id) from keystone_run").fetchone()[0]; un={a:(b,n) for a,b,n in c.execute("select id,entry,name from unit")}
    for K,(kid,i,s) in enumerate(c.execute("select id,instance_id,started_ms from keystone_run where run_id=? order by id",(run,)).fetchall(),1):
        mem={g:(n[:4],r) for g,n,r in c.execute("select guid,name,role from keystone_member where keystone_run=?",(kid,))}; tk=[g for g in mem if "ank" in mem[g][1]][0]
        t0=min([b for u,b in c.execute("select unit,begin_ms from creature_combat where run_id=? and instance_id=?",(run,i)) if un[u][0] in SN] or [0])
        if not t0: continue
        for t,p in c.execute("select t,payload from event_row where run_id=? and guid=? and feature='pull' and type='chain' and payload like '%tank_health%' and t between ? and ?",(run,tk,t0-2000,t0+110000)).fetchall():
            p=json.loads(p)
            if p.get("result")!="stop": continue
            print(f"== {db} key {K} stop at {(t-t0)/1000:+.1f} hp {p['tank_hp_pct']:.0f}% leg {p['leg']}/{p['legs']}")
            print("   hp",[(round((x-t)/1000,1),round(100*h/m),(a//100,b//100)) for x,h,m,a,b in c.execute("select t,hp,max_hp,x,y from member_sample where run_id=? and guid=? and t between ? and ?",(run,tk,t-7000,t+5000)).fetchall()][::2])
            d=collections.Counter(); n=collections.Counter()
            mh=c.execute("select max_hp from member_sample where run_id=? and guid=? and t<=? order by t desc limit 1",(run,tk,t)).fetchone()[0]
            for src,sp,am,ab in c.execute("select source,spell,health_removed,absorbed from damage_taken where run_id=? and guid=? and t between ? and ?",(run,tk,t-8000,t)): k=(un.get(src,("?","?"))[1],sp); d[k]+=am or 0; n[k]+=1
            print("   took % of max:",[(k[0],name(k[1]) if k[1] else "melee",n[k],round(100*v/mh)) for k,v in d.most_common(9)],"sum",round(100*sum(d.values())/mh))
            hl=collections.Counter()
            for g,sp,ef in c.execute("select guid,spell,effective from heal_done where run_id=? and target in (select id from unit where low=? and guid like 'Player%') and t between ? and ?",(run,tk,t-8000,t)): hl[(mem.get(g,('?',))[0],sp)]+=ef or 0
            print("   healed %:",[(k[0],name(k[1]),round(100*v/mh)) for k,v in hl.most_common(6)])
            print("   casts:",[(round((x-t)/1000,1),name(q.get('spell'))) for x,pp in c.execute("select t,payload from event_row where run_id=? and guid=? and subsystem='Combat' and feature='rotation' and type='cast' and t between ? and ?",(run,tk,t-10000,t+6000)) for q in[json.loads(pp)]][:24])
