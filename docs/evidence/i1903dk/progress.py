import sqlite3,sys
for db in sys.argv[1:]:
    q=sqlite3.connect(f"file:{db}?mode=ro",uri=True); print(db)
    for i,s,r in q.execute("select instance_id,started_ms,route from keystone_run order by 1").fetchall():
        k=[]
        for T in (60,120,180,240,300,360,420):
            k.append(q.execute("select count(*) from creature_combat where instance_id=? and end_ms<=? and end_hp=0 or instance_id=? and end_ms<=? and end_by='died'",(i,s+T*1000,i,s+T*1000)).fetchone()[0])
        b=[q.execute("select count(*) from creature_combat where instance_id=? and begin_ms<=?",(i,s+T*1000)).fetchone()[0] for T in (60,120,180,240,300,360,420)]
        d=[round((t-s)/1000) for (t,) in q.execute("select t from event_row where type='died' and feature='death' and t>=? and guid in(select guid from keystone_member m join keystone_run k on k.id=m.keystone_run where k.instance_id=?) order by t",(s,i))]
        print(i,r,'killed',k,'engaged',b,'deaths',d)
    print(q.execute("select end_by,count(*) from creature_combat group by 1").fetchall())
