"""ended.py ARCHIVE: the keys whose boss (h: The Hoardmonger, s: Sentinel of Winter) is dead, with the fight's seconds."""
import sqlite3,sys,time
c=sqlite3.connect(f'file:{sys.argv[1]}?mode=ro',uri=True,timeout=20)
k=[x for x in c.execute("select k.id,k.run_id,k.instance_id,k.started_ms,(select name from keystone_member m where m.keystone_run=k.id limit 1) from keystone_run k").fetchall() if x[4] and x[4][-2] in 'vw']
done=0; out=[]; now=time.time()*1000
for i,run,inst,st,n in k:
    boss='The Hoardmonger' if n[-2]=='v' else 'Sentinel of Winter'
    r=c.execute("select c.begin_ms,c.end_ms,c.end_by,c.end_hp*100.0/c.max_hp from creature_combat c join unit u on u.id=c.unit where c.run_id=? and c.instance_id=? and u.name=? and c.begin_ms>=? order by c.begin_ms",(run,inst,boss,st)).fetchall()
    killed=[x for x in r if x[2]=='killed']; done+=bool(killed)
    d=c.execute("select count(*) from event_row where run_id=? and feature='death' and type='died' and t>=? and t<=? and guid in (select guid from keystone_member where keystone_run=?)",(run,st,killed[0][1] if killed else 1e15,i)).fetchone()[0]
    out.append(f"{n[-2:]}:{'%d-%d'%((r[0][0]-st)/1000,((killed[0][1] if killed else now)-st)/1000) if r else '-'}{' KILLED' if killed else ''}{' pulls %d'%len(r) if len(r)>1 else ''}{' dead %d'%d if d else ''}")
print(len(k),done,int((now-min(x[3] for x in k))/1000) if k else 0,' | '.join(out))
