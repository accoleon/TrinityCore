exec(open('/tmp/i1903th/pj.py').read().split("for i,inst")[0])
import math
for i,inst,st in c.execute("select id,instance_id,started_ms from keystone_run where run_id=? order by 2",(run,)).fetchall():
    r=c.execute("select cc.begin_ms,cc.begin_x,cc.begin_y from creature_combat cc join unit u on u.id=cc.unit where cc.run_id=? and cc.instance_id=? and u.guid like '%00000000BB' and u.entry=245855",(run,inst)).fetchone()
    L=c.execute("select begin_ms,begin_x,begin_y,u.name from creature_combat cc join unit u on u.id=cc.unit where cc.run_id=? and cc.instance_id=? and begin_ms between ? and ? and u.entry not in (1)",(run,inst,st+95000,st+165000)).fetchall()
    if r: print(inst,round((r[0]-st)/1000,1),'others entering combat within 3 s:',[(n[:18],a-r[0],round(math.hypot(x-r[1],y-r[2]))) for a,x,y,n in L if abs(a-r[0])<3000 and a!=r[0] or (a==r[0] and x!=r[1])][:6])
