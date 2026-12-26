"""gap.py ARCHIVE: how late the server's half-second samples of the creatures came while the keys ran to Loa Speaker Nanea's end: the delay over 500 ms between two samples of one instance."""
import sqlite3,sys
c=sqlite3.connect(f'file:{sys.argv[1]}?mode=ro',uri=True); rn=c.execute('select max(run_id) from keystone_run').fetchone()[0]; D=[]
for k,i,s in c.execute('select id,instance_id,started_ms from keystone_run where run_id=?',(rn,)).fetchall():
    g=c.execute('select guid from keystone_member where keystone_run=? limit 1',(k,)).fetchone()[0]
    e=c.execute("select max(cc.end_ms) from creature_combat cc join unit u on u.id=cc.unit where cc.run_id=? and cc.instance_id=? and u.entry=244889",(rn,i)).fetchone()[0]
    t=[x for (x,) in c.execute('select distinct t from member_sample where run_id=? and guid=? and t between ? and ? order by t',(rn,g,s,e or s+300000))]; D+=[max(0,b-a-500) for a,b in zip(t,t[1:])]
D.sort(); print('samples',len(D),'late by ms: median',D[len(D)//2],'p95',D[int(.95*len(D))],'p99',D[int(.99*len(D))],'max',D[-1])
