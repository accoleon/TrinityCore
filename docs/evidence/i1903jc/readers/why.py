import sqlite3,json,sys
db,name,enc,frm,to=sys.argv[1],sys.argv[2],int(sys.argv[3]),float(sys.argv[4]),float(sys.argv[5])
feat=sys.argv[6].split(",") if len(sys.argv)>6 else None
c=sqlite3.connect(f"file:{db}?mode=ro",uri=True); run=c.execute("select max(run_id) from run").fetchone()[0]
g=c.execute("select guid from bot where name=?",(name,)).fetchone()[0]
o=c.execute("select opened_ms from encounter where run_id=? and instance_id=? and name='Nalorakk'",(run,enc)).fetchone()[0]
for t,f,p in c.execute("select t,feature,payload from event where run_id=? and guid=? and t between ? and ? order by t",(run,g,o+frm*1000,o+to*1000)):
    if feat and f not in feat: continue
    print("%.2f %s %s"%((t-o)/1000,f,p[:330]))
