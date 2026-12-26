"""warb.py ARCHIVE: the causeway's two Grizzled Warbringers straight from the server's record: seconds from the first blow of the causeway fight to each one's death, how far apart, and the five sleeping spawns' fights before Loa Speaker Nanea."""
import sqlite3,sys,statistics as st
c=sqlite3.connect(f'file:{sys.argv[1]}?mode=ro',uri=True); rn=c.execute('select max(run_id) from keystone_run').fetchone()[0]; G=[]
for k,i,s in c.execute('select id,instance_id,started_ms from keystone_run where run_id=? order by id',(rn,)).fetchall():
    n=c.execute('select name from keystone_member where keystone_run=? limit 1',(k,)).fetchone()[0][-3:]
    na=c.execute("select min(cc.begin_ms) from creature_combat cc join unit u on u.id=cc.unit where cc.run_id=? and cc.instance_id=? and u.entry=244889 and cc.begin_ms>?",(rn,i,s)).fetchone()[0]
    if not na: print(n,'never at Nanea'); continue
    R=c.execute("select u.name,cc.begin_ms,cc.end_ms,cc.begin_x,cc.begin_y,cc.killer is not null from creature_combat cc join unit u on u.id=cc.unit where cc.run_id=? and cc.instance_id=? and cc.begin_ms between ? and ? and u.name not like '%Totem' order by cc.begin_ms",(rn,i,s+99000,na-1)).fetchall()
    b0=min(x[1] for x in R); W=sorted((x[2]-b0)/1000 for x in R if x[0]=='Grizzled Warbringer' and x[2])
    five=sum(4808<(x[3] or 0)<4821 for x in R); G.append(W[-1]-W[0]); print(n,'Warbringers dead',[round(x,1) for x in W],'apart %.1f'%G[-1],'| fights',len(R),'| of the sleeping five',five)
print('median apart %.1f, at most 8 s in %d of %d'%(st.median(G),sum(x<=8 for x in G),len(G)))
