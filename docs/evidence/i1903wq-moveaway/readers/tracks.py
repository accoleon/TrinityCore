"""Writes one block per creature that ran at least 5 samples on the party's tank: 'n key unit entry' then its samples and the tank's."""
import sqlite3,sys,collections
db,lo,hi=sys.argv[1],float(sys.argv[2]),float(sys.argv[3])
c=sqlite3.connect(f"file:{db}?mode=ro",uri=True)
for k,inst,st in c.execute("select id,instance_id,started_ms from keystone_run order by id").fetchall():
    tank,name=c.execute("select guid,name from keystone_member where keystone_run=? and role='tank'",(k,)).fetchone()
    u={r[0] for r in c.execute("select id from unit where low=? and entry=0 and name=?",(tank,name))}
    T=c.execute("select t,x,y,z from member_sample where guid=? and t between ? and ? order by t",(tank,st+lo*1000-3000,st+hi*1000+3000)).fetchall()
    tr=collections.defaultdict(list)
    for r in c.execute("select t,unit,entry,x,y,z,flags,target from creature_sample s join unit u on u.id=s.unit where instance_id=? and t between ? and ? order by t",(inst,st+lo*1000,st+hi*1000)): tr[r[1]].append(r)
    for uid,v in tr.items():
        run=[]
        def flush():
            if len(run)>=5:
                print('n',name[-2:],uid,run[0][2]); a,b=run[0][0],run[-1][0]
                for t in T:
                    if a-1500<=t[0]<=b+1500: print('t',(t[0]-st)/1000,t[1]/100,t[2]/100,t[3]/100)
                for r in run: print('c',(r[0]-st)/1000,r[3]/100,r[4]/100,r[5]/100)
                print('e 0 0 0 0')
        for r in v:
            if r[7] in u and (r[6] or 0)&2 and not (r[6]&(8|16|64)) and (not run or r[0]-run[-1][0]<1700): run.append(r)
            else: flush(); run=[]
        flush()
