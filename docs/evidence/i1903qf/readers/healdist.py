"""healdist.py DB..: every death of a key's member other than the healer with the healer alive: the yards between them 1.5 s before it"""
import sqlite3,sys
for f in sys.argv[1:]:
    c=sqlite3.connect(f'file:{f}?mode=ro',uri=True); R=c.execute('select max(run_id) from keystone_run').fetchone()[0]; o=[]
    for k,i,s,rt in c.execute('select id,instance_id,started_ms,route from keystone_run where run_id=? order by instance_id',(R,)).fetchall():
        M=dict(c.execute('select guid,role from keystone_member where keystone_run=?',(k,)).fetchall()); h=next(g for g in M if M[g]=='healer')
        for g in M:
            if g==h: continue
            p=1
            for t,hp in c.execute('select t,hp from member_sample where run_id=? and guid=? and t>=? order by t',(R,g,s)).fetchall():
                if hp==0 and p>0:
                    q=lambda w:c.execute('select x/100.0,y/100.0,hp from member_sample where run_id=? and guid=? and t<=? order by t desc limit 1',(R,w,t-1500)).fetchone()
                    a,b=q(g),q(h)
                    if a and b and b[2]>0: o.append((i,round((t-s)/1e3),M[g],round(((a[0]-b[0])**2+(a[1]-b[1])**2)**.5)))
                p=hp
    print(f,'deaths with the healer alive',len(o),'healer over 40 yd off',sum(x[3]>40 for x in o)); print('  ',sorted(o))
