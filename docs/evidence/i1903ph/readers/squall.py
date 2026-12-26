# squall.py DB RUN : each Raging Squall touch: member, second, its places before, the squall's path beside
import sys,sqlite3,math
d=sqlite3.connect(f'file:{sys.argv[1]}?mode=ro',uri=True); rn=int(sys.argv[2]); only=sys.argv[3].split(',') if len(sys.argv)>3 else None
for kr,inst,route,st in d.execute('select id,instance_id,route,started_ms from keystone_run where run_id=?',(rn,)).fetchall():
    if only and str(inst) not in only: continue
    M=dict(d.execute('select guid,spec from keystone_member where keystone_run=?',(kr,)))
    casts=d.execute("select count(distinct begin_ms/3000) from creature_combat c join unit u on u.id=c.unit where run_id=? and instance_id=? and name='Raging Squall'",(rn,inst)).fetchone()[0]
    H=d.execute("select t,guid,spell,source,damage,max_hp,killed,x/100.0,y/100.0 from damage_taken where run_id=? and instance_id=? and spell in(1235641,1235640) order by t",(rn,inst)).fetchall()
    print('##',inst,route,'casts',casts,'hits',len(H))
    for t,g,sp,src,dm,mx,k,x,y in H:
        print('  %.1f'%((t-st)/1000),M[g],sp,'%d%%'%(100*dm/mx),'KILLED' if k else '','at (%.1f,%.1f)'%(x,y))
        if only:
            for q in range(-12,1):
                a=t+q*500; m=d.execute('select x,y from member_sample where guid=? and t<=? order by t desc limit 1',(g,a)).fetchone()
                S=d.execute("select c.unit,c.x,c.y from creature_sample c join unit u on u.id=c.unit where c.run_id=? and instance_id=? and name='Raging Squall' and t between ? and ? group by c.unit",(rn,inst,a-600,a)).fetchall()
                if m: print('     %+.1f me (%.1f,%.1f)'%(q/2,m[0]/100,m[1]/100),' '.join(sorted('%.1f yd (%.0f,%.0f)'%(math.hypot(m[0]-s[1],m[1]-s[2])/100,s[1]/100,s[2]/100) for s in S)))
