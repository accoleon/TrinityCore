"""begun.py: the keys of the running round: clock, members seen in the last 5 s, creatures fought, Pulverize's hits on the tank and off it, deaths."""
import sqlite3
c=sqlite3.connect('file:/home/accoleon/wowmidnight/stacks/active/i1903vr/logs/worldserver/bots-events.sqlite?mode=ro',uri=True);R=c.execute('select max(run_id) from run').fetchone()[0]
now=c.execute('select max(t) from member_sample where run_id=?',(R,)).fetchone()[0];K=c.execute('select id,instance_id,started_ms from keystone_run where run_id=?',(R,)).fetchall()
print('run',R,'keys',len(K),'began within s',(max(k[2] for k in K)-min(k[2] for k in K))/1000 if K else None)
P=D=T=0
for i,ins,s in K:
    M=dict(c.execute('select guid,role from keystone_member where keystone_run=?',(i,)));h=[g for g, in c.execute('select guid from damage_taken where run_id=? and instance_id=? and spell=1240280',(R,ins))]
    d=[(round((t-s)/1000),g) for t,g in c.execute("select t,guid from event_row where run_id=? and instance_id=? and feature='death' and type='died'",(R,ins)) if g in M]
    t=sum(M.get(g)=='tank' for g in h);T+=t;P+=len(h)-t;D+=len(d)
    print(i,'clock',round((now-s)/1000),'members',c.execute('select count(distinct guid) from member_sample where instance_id=? and run_id=? and t>?',(ins,R,now-5000)).fetchone()[0],'fought',c.execute('select count(*) from creature_combat where run_id=? and instance_id=? and begin_ms>=?',(R,ins,s)).fetchone()[0],'Pulverize tank',t,'others',len(h)-t,'deaths',d)
print('all: Pulverize on tanks',T,'off',P,'deaths',D)
