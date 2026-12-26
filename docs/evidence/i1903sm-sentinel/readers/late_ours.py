"""late_ours.py DB INST CYCLE: the boss, its tank and the Raging Squalls from the cast on, each two seconds"""
import sqlite3,sys,math
from dl import fights
d=sqlite3.connect(f'file:{sys.argv[1]}?mode=ro',uri=True); inst,c=int(sys.argv[2]),int(sys.argv[3]); R=d.execute('select max(run_id) from encounter').fetchone()[0]
eid,run,inst,a,e,res,ks=[f for f in fights(d,3208) if f[2]==inst and f[1]==R][0]
tk=d.execute("select guid from keystone_member where keystone_run=? and role='tank'",(ks[0],)).fetchone()[0]
for s in range(12,40,2):
    t=a+c*63100+s*1000
    q=lambda en:[(round(x/100),round(y/100)) for x,y,_ in d.execute('select cs.x,cs.y,max(cs.t) from creature_sample cs join unit u on u.id=cs.unit where cs.run_id=? and cs.instance_id=? and u.entry=? and cs.t between ? and ? group by cs.unit',(run,inst,en,t-1500,t+300))]
    b=q(244100); m=d.execute('select x/100,y/100 from member_sample where guid=? and run_id=? and t<=? order by t desc limit 1',(tk,run,t)).fetchone(); S=q(244696)
    print(s,'boss',b,'tank',m,'squalls',S,'nearest to the boss',sorted(round(math.hypot(x-b[0][0],y-b[0][1])) for x,y in S)[:3] if b else '','cores',q(244759))
