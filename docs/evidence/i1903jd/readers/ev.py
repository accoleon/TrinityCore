import sqlite3,json,sys,collections
db,run,enc,name,a,b=sys.argv[1:7]; skip=set(sys.argv[7].split(',')) if len(sys.argv)>7 else set()
c=sqlite3.connect(f'file:{db}?mode=ro',uri=True)
o=c.execute('select opened_ms from encounter where id=?',(enc,)).fetchone()[0]
g=c.execute('select guid from encounter_player where encounter=? and name like ?',(enc,name+'%')).fetchone()[0]
for t,f,ty,x,y,p in c.execute("select t,subsystem||'.'||feature,type,x,y,payload from event where run_id=? and guid=? and t between ? and ? order by t,id",(run,g,o+float(a)*1000,o+float(b)*1000)):
    if f in skip or f+':'+ty in skip: continue
    print(f"{(t-o)/1000:6.1f} {f}:{ty} ({x and round(x,1)},{y and round(y,1)}) {p[:260]}")
