import sqlite3,sys,json
db,label,lo,hi=sys.argv[1],sys.argv[2],float(sys.argv[3]),float(sys.argv[4]);skip=set((sys.argv[5] if len(sys.argv)>5 else '').split(','))
d=sqlite3.connect(f'file:{db}?mode=ro',uri=True)
for k,inst,s in d.execute('select id,instance_id,started_ms from keystone_run').fetchall():
    m=d.execute('select guid,name from keystone_member where keystone_run=? and spec=261',(k,)).fetchone()
    if not m or not m[1].endswith(label): continue
    for t,f,ty,p in d.execute('select t,feature,type,payload from event_row where guid=? and t between ? and ? order by t,id',(m[0],s+lo*1000,s+hi*1000)):
        if f in skip or f+'.'+ty in skip: continue
        print(f'{(t-s)/1000:.2f}',f,ty,p[:420])
