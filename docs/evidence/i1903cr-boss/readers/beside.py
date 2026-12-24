import sqlite3,json,collections
T='/home/accoleon/.claude-personal/jobs/25936b7b/tmp/'
rows=[]
for db in ('lq17','lq18','lq19','lq20','lq21','lq22'):
    c=sqlite3.connect(f'file:{T}{db}.sqlite?mode=ro',uri=True); R=c.execute("select max(run_id) from keystone_run").fetchone()[0]
    for kid,inst,st in c.execute("select id,instance_id,started_ms from keystone_run where run_id=? order by id",(R,)).fetchall():
        mem=[r[0] for r in c.execute("select guid from keystone_member where keystone_run=?",(kid,))]
        deaths=sorted(r[0] for r in c.execute(f"select t from damage_taken where run_id=? and instance_id=? and killed=1 and guid in ({','.join(map(str,mem))})",(R,inst)))
        for u,b,e,ehp in c.execute("select cc.unit,begin_ms,end_ms,end_hp from creature_combat cc join unit u on u.id=cc.unit where run_id=? and instance_id=? and u.entry=241812 order by begin_ms",(R,inst)).fetchall():
            e=e or b+400000
            q=c.execute("select t,payload from event_row where run_id=? and instance_id=? and type='leftover' and t between ? and ? order by t",(R,inst,b-60000,b+3000)).fetchall()
            ch=None;kind=None;first=None;n=0;hp=None
            for t,p in q:
                d=json.loads(p)
                if d.get('chance',-1)>=0 and (d.get('boss')==True or 'boss_projection' in (d.get('why')or'') or d['result']=='too_heavy'):
                    if first is None: first=(round(d['chance'],2),round((t-b)/1000))
                    ch=d['chance']; kind=d['result']
                if d['result']=='boss_joined': n=d['creatures']; hp=d['health_pct']
            # pack's time: until all trash engaged at b is dead
            comp=[r for r in c.execute("select u.entry,begin_ms,end_ms,end_by,reason from creature_combat cc join unit u on u.id=cc.unit where run_id=? and instance_id=? and boss=0 and begin_ms<=? and (end_ms is null or end_ms>?)",(R,inst,b+1000,b+1000))]
            pe=max([min(r[2] or e,e) for r in comp],default=b)
            dp=[round((x-b)/1000) for x in deaths if b<=x<=pe]; d60=[round((x-b)/1000) for x in deaths if b<=x<=b+60000]; da=[round((x-b)/1000) for x in deaths if b<=x<=e+3000]
            rows.append((db,kid,round((b-st)/1000),n,hp and round(hp),kind,ch and round(ch,2),first,len(comp),round((pe-b)/1000),dp,d60,da,round((e-b)/1000)))
print('db kid pull n hp% kind chance first(ch,t) trash packsec deaths_pack d60 all dur')
for r in rows: print(*r)
