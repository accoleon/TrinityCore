import sqlite3,sys,json
f,w,lo,hi=sys.argv[1],int(sys.argv[2]),float(sys.argv[3]),float(sys.argv[4])
c=sqlite3.connect(f); t0,ar,tank=c.execute("select t,arch,tank from win where id=?",(w,)).fetchone()
nm={g:n[:4] for g,n in c.execute("select guid,name from nm where arch=?",(ar,))}
for t,g,ft,ty,p in c.execute("select t,guid,feature,type,payload from ev where win=? and (feature in('gate') or feature='pull' and type in('carry','chain','walk_plan','prepull','leftover') or feature='wipe' or feature='death' and type='died' or feature='controller' and type='order' and payload like '%\"kind\":\"gate\"%') order by t",(w,)):
    r=(t-t0)/1000
    if lo<=r<=hi:
        d=json.loads(p)
        for q in('group','instance_id','party','guid','boss','target_guid','target_entry','spell','spell_name','map','killer_guid','costs'): d.pop(q,None)
        print(f"{r:6.1f} {nm.get(g)} {ft}.{ty} {json.dumps(d)[:int(sys.argv[5]) if len(sys.argv)>5 else 330]}")
