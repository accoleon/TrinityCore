"""split.py DB..: seconds between 700 and 1300 s of each key in which the healer stands over 45 yd from the tank with both in the fight, and the deaths then"""
import sqlite3,sys,collections
for f in sys.argv[1:]:
    c=sqlite3.connect(f'file:{f}?mode=ro',uri=True); R=c.execute('select max(run_id) from keystone_run').fetchone()[0]; print('==',f)
    for k,i,s,rt in c.execute('select id,instance_id,started_ms,route from keystone_run where run_id=? order by instance_id',(R,)).fetchall():
        M={r:g for g,r in c.execute("select guid,role from keystone_member where keystone_run=?",(k,))}
        def P(g): return {t//500:(x/100,y/100,hp) for t,x,y,hp in c.execute('select t,x,y,hp from member_sample where run_id=? and guid=? and t between ? and ?',(R,g,s+700000,s+1300000))}
        a,b=P(M['healer']),P(M['tank']); far=sorted(q for q in a if q in b and a[q][2]>0 and b[q][2]>0 and ((a[q][0]-b[q][0])**2+(a[q][1]-b[q][1])**2)**.5>45)
        S=[]
        for q in far:
            if S and q-S[-1][1]<=3: S[-1][1]=q
            else: S.append([q,q])
        hits=lambda x,y:c.execute('select count(*),max(hp*0+health_removed*100.0/max_hp) from damage_taken where run_id=? and instance_id=? and guid<>? and t between ? and ?',(R,i,M['healer'],x,y)).fetchone()
        print(f'i{i} {rt}',' '.join(f'{(x*500-s)/1e3:.0f}-{(y*500-s)/1e3:.0f}(hits {hits(x*500,y*500)[0]})' for x,y in S if y-x>=6))
