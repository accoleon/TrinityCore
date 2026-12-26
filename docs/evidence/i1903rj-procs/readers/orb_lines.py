"""Launches of the orb (Arcane Barrage 44425 / Arcane Orb 153626 followed by strikes of 153640): the angle between the line to the cast's target and the strikes, and the farthest strike's yards."""
import sqlite3,sys,math,collections as C
A=[];F=[]
for a in sys.argv[1:]:
    n,p=a.split('=');c=sqlite3.connect(f'file:{p}?mode=ro',uri=True);R=c.execute('select max(run_id) from keystone_run').fetchone()[0]
    for g,i in c.execute("select m.guid,k.instance_id from keystone_member m join keystone_run k on k.id=m.keystone_run where k.run_id=? and m.spec=62",(R,)).fetchall():
        S=c.execute('select t,target from damage_done where run_id=? and guid=? and spell=153640 order by t',(R,g)).fetchall()
        L=c.execute('select t,target from damage_done where run_id=? and guid=? and spell=44425 order by t',(R,g)).fetchall(); lt=-9999
        for t,tg in L:
            if t-lt<900: continue
            lt=t; m=c.execute('select x/100.,y/100. from member_sample where run_id=? and guid=? and t between ? and ? order by abs(t-?) limit 1',(R,g,t-1200,t+300,t-300)).fetchone()
            def at(u,tt):
                return c.execute('select x/100.,y/100. from creature_sample where run_id=? and instance_id=? and t between ? and ? and unit=? order by abs(t-?) limit 1',(R,i,tt-600,tt+600,u,tt)).fetchone()
            q=at(tg,t)
            if not m or not q: continue
            b=math.atan2(q[1]-m[1],q[0]-m[0])
            for ts,u in S:
                if t-300<ts<t+2200:
                    w=at(u,ts)
                    if w:
                        d=math.dist(w,m)
                        if d>12: A.append(abs(math.degrees((math.atan2(w[1]-m[1],w[0]-m[0])-b+math.pi)%(2*math.pi)-math.pi))); F.append(d)
A.sort();F.sort()
q=lambda v,p:round(v[int(p*(len(v)-1))],1)
print('strikes over 12 yd',len(A),'degrees off the line to the target: median',q(A,.5),'75%',q(A,.75),'90%',q(A,.9),'over 30',sum(x>30 for x in A),'| yards: 90%',q(F,.9),'99%',q(F,.99),'max',q(F,1))
