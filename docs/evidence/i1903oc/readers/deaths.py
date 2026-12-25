# each death of a key within 330 s: the last 6 s' damage by spell, the living creatures it fought, the tank's distance, the gather's last steps. usage: deaths.py DB RUN [LIMIT_S]
import sqlite3,json,sys,collections as C
d=sqlite3.connect(f'file:{sys.argv[1]}?mode=ro',uri=True); run=int(sys.argv[2]); lim=float(sys.argv[3]) if len(sys.argv)>3 else 330
SN={1239871:'Cryo Surge',1240280:'Pulverize',1241464:'Glacial Tomb',0:'melee',1:'melee',1252825:'Harsh Winds'}
for inst,route,st in d.execute("select instance_id,route,started_ms from keystone_run where run_id=? order by route,instance_id",(run,)).fetchall():
    for t,g,n,s in d.execute("select t.t,t.guid,b.name,t.spell from damage_taken t join bot b on b.guid=t.guid where t.run_id=? and t.instance_id=? and killed=1 and t.t<=? order by t.t",(run,inst,st+lim*1000)).fetchall():
        dm=C.Counter()
        for sp,am in d.execute("select spell,damage from damage_taken where run_id=? and guid=? and t between ? and ?",(run,g,t-6000,t+100)): dm[sp]+=am
        T=sum(dm.values()) or 1
        al=C.Counter(e for e, in d.execute("select u.entry from (select d.target u,max(d.t) m,min(d.t) a from damage_done d where run_id=? and instance_id=? group by d.target) q join unit u on u.id=q.u where q.a<=? and q.m>=? and u.guid like 'Creature%'",(run,inst,t,t)))
        ch=[(round((a-st)/1000),json.loads(p).get('result')) for a,p in d.execute("select t,payload from event_row where run_id=? and instance_id=? and feature='pull' and type='chain' and t between ? and ? and payload not like '%member_wait%' and payload not like '%\"target\"%' order by t",(run,inst,t-25000,t))][-7:]
        P=lambda who:d.execute("select x/100.0,y/100.0 from member_sample where run_id=? and guid=? and t between ? and ? order by abs(t-?) limit 1",(run,who,t-1500,t+500,t-500)).fetchone()
        tk=d.execute("select guid from keystone_member m join keystone_run k on k.id=m.keystone_run where k.run_id=? and k.instance_id=? and role='tank'",(run,inst)).fetchone()[0]; p,q=P(g),P(tk)
        print(f"{route} {inst} {(t-st)/1000:.0f}s {n} by {SN.get(s,s)}, {((p[0]-q[0])**2+(p[1]-q[1])**2)**.5 if p and q else -1:.0f} yd from the tank | 6 s: {[(SN.get(k,k),f'{100*v//T}%') for k,v in dm.most_common(5)]} | fought {dict(al)} | {ch}")
