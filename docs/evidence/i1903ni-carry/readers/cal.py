import sqlite3,json,collections as C
rows=[]
for s in('mb','nd'):
    d=sqlite3.connect(s+'.db')
    for inst,st in d.execute("select instance_id,started_ms from keystone_run where run_id=3"):
        dl=[t for t, in d.execute("select distinct t from damage_taken where instance_id=? and killed=1 order by t",(inst,))]
        cc=[(b,e or 9e18) for b,e in d.execute("select c.begin_ms,c.end_ms from creature_combat c join unit u on u.id=c.unit where c.instance_id=? and u.entry=245855",(inst,))]
        for t,p in d.execute("select t,payload from event_row where instance_id=? and feature='pull' and type='capacity' and t>=?",(inst,st)):
            j=json.loads(p)
            if j.get('result')!='outcome' or j.get('proj_death_chance',-1)<0: continue
            a=t-j['fight_s']*1000-2000
            rows.append((s,j['proj_death_chance'],sum(a<=x<=t+1000 for x in dl),any(b<t-3000 and e>a for b,e in cc),j['outcome']))
for sp in(True,False):
    for lo,hi in((0,.05),(.05,.1),(.1,.2),(.2,.35),(.35,.6),(.6,1.01)):
        q=[r for r in rows if r[3]==sp and lo<=r[1]<hi]
        if q: print('Spirit in fight' if sp else 'none',f'{lo}-{hi} n{len(q)} mean projected {sum(r[1] for r in q)/len(q):.2f} fights with a death {sum(r[2]>0 for r in q)/len(q):.2f} wipes {sum(r[4]=="wipe" for r in q)}')
