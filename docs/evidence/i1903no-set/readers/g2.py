import sqlite3,collections
db=sqlite3.connect('file:/tmp/nl/w/bots-events.sqlite?mode=ro',uri=True); run=db.execute('select max(run_id) from keystone_run').fetchone()[0]
for i,s,k in db.execute("select instance_id,started_ms,id from keystone_run where run_id=? and route like '%24460440'",(run,)).fetchall():
    print('--',i); L=[]
    for u,e,n,b,en,bh,mh,eh in db.execute("select c.unit,u.entry,u.name,(begin_ms-?)/1000.,(end_ms-?)/1000.,begin_hp,max_hp,end_hp from creature_combat c left join unit u on u.id=c.unit where c.run_id=? and c.instance_id=? and begin_ms<?+350000 order by begin_ms",(s,s,run,i,s)):
        if en and en-b<4: continue
        L.append(f'{n[:18]} {b:.0f}-{en if en is None else round(en)} {bh/1e6:.0f}/{mh/1e6:.0f}M')
    print(' | '.join(L[14:]))
