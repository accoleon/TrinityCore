import sqlite3,json,sys,math
db=sys.argv[1];R=int(sys.argv[2]);F,T=(int(sys.argv[3]),int(sys.argv[4])) if len(sys.argv)>4 else (190,330)
c=sqlite3.connect(f'file:{db}?mode=ro',uri=True)
cl={1:'War',2:'Pal',4:'Rog',6:'DK',7:'Sha'}
for n,(kid,inst,st) in enumerate(c.execute("select id,instance_id,started_ms from keystone_run where run_id=? order by id",(R,)).fetchall(),1):
    mem=dict(c.execute("select guid,class from keystone_member where keystone_run=?",(kid,)))
    for e,sp,b,x,y in c.execute("select u.entry,u.low,begin_ms,begin_x,begin_y from creature_combat cc join unit u on u.id=cc.unit where run_id=? and instance_id=? and u.entry in(245855,241816) and begin_ms between ? and ? order by begin_ms",(R,inst,st+F*1000,st+T*1000)).fetchall():
        out=[]
        for g,k in mem.items():
            r=c.execute("select x,y from member_sample where run_id=? and guid=? and t<=? order by t desc limit 1",(R,g,b)).fetchone()
            q=c.execute("select x,y from member_sample where run_id=? and guid=? and t<=? order by t desc limit 1",(R,g,b-3000)).fetchone()
            out.append((round(math.dist((r[0]/100,r[1]/100),(x,y)),1),round(math.dist((q[0]/100,q[1]/100),(x,y)),1),cl[k]))
        print(n,round((b-st)/1000,1),e,sp,(round(x),round(y)),sorted(out)[:3])
