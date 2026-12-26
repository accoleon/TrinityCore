"""Rumbler of the ridge in 5 s steps: health, damage by member and share on it, distance to the tank: rum.py DB RUN INST"""
import sqlite3,sys
from collections import defaultdict as D
c=sqlite3.connect(f'file:{sys.argv[1]}?mode=ro',uri=True); run=int(sys.argv[2])
for i in map(int,sys.argv[3].split(',')):
    k,s=c.execute('select id,started_ms from keystone_run where run_id=? and instance_id=?',(run,i)).fetchone()
    M={g:(x,ro) for g,x,ro in c.execute('select guid,spec,role from keystone_member where keystone_run=?',(k,))}
    tank=[g for g,m in M.items() if m[1]=='tank'][0]
    u,a,b=c.execute("select cc.unit,begin_ms,end_ms from creature_combat cc join unit u on u.id=cc.unit where cc.run_id=? and instance_id=? and u.entry=241911 order by begin_ms desc limit 1",(run,i)).fetchone()
    N={x:(n,e) for x,n,e in c.execute('select id,name,entry from unit')}
    print('instance',i,'Rumbler',(a-s)//1000,(b-s)//1000)
    for t in range(a,b,6000):
        h=c.execute('select x,y,hp,max_hp from creature_sample where run_id=? and instance_id=? and unit=? and t between ? and ? order by t limit 1',(run,i,u,t,t+6000)).fetchone()
        tp=c.execute('select x,y,hp,max_hp from member_sample where run_id=? and guid=? and t between ? and ? order by t limit 1',(run,tank,t,t+6000)).fetchone()
        o=[];AL=D(int)
        for g,(sp,ro) in M.items():
            R=c.execute('select target,sum(amount+absorbed) from damage_done where run_id=? and guid=? and t between ? and ? group by 1',(run,g,t,t+6000)).fetchall(); al=sum(r[1] for r in R); on=sum(r[1] for r in R if r[0]==u)
            for x in R: AL[N[x[0]][0] if x[0] in N else x[0]]+=x[1]
            o.append(f"{sp}:{al/6e3:.0f}k/{100*on/al if al else 0:.0f}%")
        d=((h[0]-tp[0])**2+(h[1]-tp[1])**2)**.5/100 if h and tp else -1
        top=sorted(AL.items(),key=lambda x:-x[1])[:3]
        print((t-s)//1000,f"hp {100*h[2]/h[3]:.0f}% of {h[3]/1e6:.0f}M" if h else '-',f"dtank {d:.0f}",' '.join(o),[(str(n)[:10],round(v/6e3)) for n,v in top])
