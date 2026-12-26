import sqlite3,json,sys,collections
db=sqlite3.connect(sys.argv[1] if len(sys.argv)>1 else 'i1903qx-keys.sqlite')
tot=collections.Counter()
for kr,run,start,end in db.execute("select id,run_id,started_ms,coalesce(ended_ms,9e15) from keystone_run").fetchall():
    for g,n in db.execute("select guid,name from keystone_member where keystone_run=? and spec=62",(kr,)).fetchall():
        rows=[(t,ty,json.loads(p)) for t,ty,p in db.execute("select t,type,payload from event_row where run_id=? and guid=? and t between ? and ? and feature='rotation' and type in ('cast','cast_verified','cast_unverified') order by t",(run,g,start,end))]
        surge=[(t,p.get('outcome'),p.get('moved_yd')) for t,ty,p in rows if p.get('what')=='face_hold_end' and p.get('spell')==365350]
        begins=[t for t,ty,p in rows if p.get('what')=='face_hold' and p.get('spell')==365350]
        touch=[t-(p.get('read_ms') or 0) for t,ty,p in rows if ty!='cast' and p.get('spell')==321507]
        land=[t for t,o,_ in surge if o=='landed']
        w3=[min((x-t for x in touch if -3000<=x-t<=25000),default=None) for t in land]
        ok=sum(1 for x in w3 if x is not None and x<=3000)
        tot['land']+=len(land); tot['ok']+=ok; tot['fail']+=len(surge)-len(land); tot['touch']+=len(touch)
        print(n,'begun',len(begins),'landed',len(land),'touch<=3s',ok,'others',[(round((t-start)/1000),x and x/1000) for t,x in zip(land,w3) if x is None or x>3000])
        print('    failed',[(round((t-start)/1000,1),o,round(m or 0,1)) for t,o,m in surge if o!='landed'])
print(tot)
