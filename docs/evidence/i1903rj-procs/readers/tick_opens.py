"""The opening strikes of the worn procs up to second 420: what set the proc off (a hit or a tick), the target's yards to its caster, whether the target
walked, the creature's yards to the tank and the seconds since the member last attacked that target itself."""
import sqlite3,sys,json,math,collections as C
PROC={1310209,1310088,1306639,432616}; TICK={}
T=C.Counter()
for a in sys.argv[2:]:
    n,p=a.split('=');c=sqlite3.connect(f'file:{p}?mode=ro',uri=True);R=c.execute('select max(run_id) from keystone_run').fetchone()[0]
    U={x:(g,nm) for x,g,nm in c.execute('select id,guid,name from unit')}
    for k,i,st in c.execute('select id,instance_id,started_ms from keystone_run where run_id=?',(R,)).fetchall():
        for t,g,pl in c.execute("select t,guid,payload from event_row where run_id=? and instance_id=? and feature='pull' and type='area_hit' and t<?",(R,i,st+float(sys.argv[1])*1000)).fetchall():
            j=json.loads(pl)
            if j['spell'] not in PROC: continue
            D=c.execute('select t,spell,target,kind,flags from damage_done where run_id=? and guid=? and t between ? and ? order by t',(R,g,t-15000,t+40)).fetchall()
            hit=[d for d in D if d[1]==j['spell'] and abs(d[0]-t)<=40]; tg={d[2] for d in hit if U.get(d[2],('',))[0]!=j['target_guid']}
            same=[d for d in D if abs(d[0]-t)<=40 and d[1]!=j['spell'] and d[2] in tg]
            pos=lambda u,tt:(c.execute('select x/100.,y/100. from creature_sample where run_id=? and instance_id=? and unit=? and t between ? and ? order by abs(t-?) limit 1',(R,i,u,tt-1200,tt+1200,tt)).fetchone())
            cu=same[0][2] if same else (next(iter(tg)) if tg else None)
            q=pos(cu,t) if cu else None; q0=pos(cu,t-2500) if cu else None
            me=c.execute('select x/100.,y/100. from member_sample where run_id=? and guid=? order by abs(t-?) limit 1',(R,g,t)).fetchone()
            print(n,'k%d'%k,round((t-st)/1000,1),j['role'],j['spell'],j['target'][:18],str(j['spawn_id'])[-4:],'| to caster',round(j['caster_yd']),'tank',round(j['tank_yd']),'| centre',U.get(cu,(0,'?'))[1][:14],'yd to member',q and round(math.dist(q,me)),'moved',q and q0 and round(math.dist(q,q0)),'| with',[(d[1],d[3],d[4]) for d in same][:3])
