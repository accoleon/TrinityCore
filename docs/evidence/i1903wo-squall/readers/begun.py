"""begun.py DB LETTER,...: parties, done, age, line. Done: Sentinel dead (o, p); every Grizzled Warbringer of the pack the party fought dead (q)."""
import sqlite3,sys,time
c=sqlite3.connect(f'file:{sys.argv[1]}?mode=ro',uri=True,timeout=20); let=sys.argv[2].split(','); last=c.execute('select max(run_id) from run').fetchone()[0]
k=c.execute("select k.id,k.run_id,k.instance_id,k.started_ms,(select name from keystone_member m where m.keystone_run=k.id limit 1) from keystone_run k").fetchall()
k=[x for x in k if x[4] and x[4][-2] in let and x[1]==last]; now=time.time()*1000; done=0; out=[]
for i,run,inst,st,n in k:
    q=lambda e:c.execute("select count(*),sum(end_by='killed'),min(begin_ms),max(end_ms) from creature_combat c join unit u on u.id=c.unit where c.run_id=? and c.instance_id=? and u.entry=? and c.begin_ms>=?",(run,inst,e,st)).fetchone()
    d=c.execute("select count(*) from event_row where run_id=? and feature='death' and type='died' and t>=? and guid in (select guid from keystone_member where keystone_run=?)",(run,st,i)).fetchone()[0]
    e=244100 if n[-2] in 'op' else 245146; m,kill,b,en=q(e); ok=bool(m and (kill or 0)>=(1 if e==244100 else 2) and kill==m); done+=ok
    out.append(f"{n[-2:]}:{'begun %d'%((b-st)/1000) if b else 'NONE'}{'/killed %d'%((en-st)/1000) if ok else ''}{'/dead %d'%d if d else ''}")
print(len(k),done,int((now-min(x[3] for x in k))/1000) if k else 0,' '.join(sorted(out)))
