"""Arcane damage per key on one route, and at each Mirror Image press the health and the yards to the nearest creature in combat. images_ours.py NAME=ARCHIVE..."""
import sqlite3,sys,json,math,statistics as S
for a in sys.argv[1:]:
    n,p=a.split('=',1); c=sqlite3.connect(f'file:{p}?mode=ro',uri=True); R=c.execute('select max(run_id) from keystone_run').fetchone()[0]; pr=[]; v=[]; keys=0
    for k,i,s,rt in c.execute('select id,instance_id,started_ms,route from keystone_run where run_id=?',(R,)).fetchall():
        for g, in c.execute('select guid from keystone_member where keystone_run=? and spec=62',(k,)).fetchall():
            keys+=1
            if rt=='log-23320902': v.append(round(c.execute('select sum(amount) from damage_done where run_id=? and instance_id=? and guid=? and t between ? and ?',(R,i,g,s,s+420000)).fetchone()[0]/420e3))
            for t,pl in c.execute("select t,payload from event_row where run_id=? and instance_id=? and guid=? and feature='cooldown' and type='cast' and t between ? and ?",(R,i,g,s,s+420000)).fetchall():
                if json.loads(pl)['spell']!=55342: continue
                me=c.execute('select x,y from member_sample where run_id=? and guid=? order by abs(t-?) limit 1',(R,g,t)).fetchone()
                d=[math.dist(me,q)/100 for q in c.execute('select x,y from creature_sample where run_id=? and instance_id=? and t between ? and ?',(R,i,t-600,t+600))]
                pr.append(((t-s)/1000,min(d,default=None)))
    d=sorted(x[1] for x in pr if x[1] is not None)
    print(n,'arcane k/s on 23320902 per key',sorted(v),'mean %.0f sd %.0f'%(S.mean(v),S.stdev(v)) if len(v)>1 else '','| images',len(pr),'per minute %.2f'%(len(pr)/keys/7),'nearest fighting creature yd median %.0f max %.0f over 40 yd %d'%(S.median(d),d[-1],sum(x>40 for x in d)))
