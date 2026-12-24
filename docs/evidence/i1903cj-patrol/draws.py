# pull 8 (chain 2147725460): what the wait before the draw answered, the planned way back, and whether 11000565 joined; usage: draws.py <event sqlite>...
import sqlite3,json,sys
for f in sys.argv[1:]:
    db=sqlite3.connect(f)
    for i,s in db.execute("select instance_id,started_ms from keystone_run order by 1").fetchall():
        ans=[];reg='-';j='-'
        for t,ty,p in db.execute("select t,type,payload from event_row where instance_id=? and t between ? and ? and feature='pull' order by t",(i,s,s+420000)):
            d=json.loads(p); T=(t-s)/1000
            if ty=='patrol_pass' and d.get('walk') in('draw','back') and T>195: ans.append('%s %s %s@%.0f'%(d['walk'],d['result'],d.get('wait_s'),T))
            if ty=='chain' and d.get('chain')==2147725460 and d['result'] in('regroup','stand_short'):
                reg='%s@%.0f walk %.0f yd, met at %.1f s, clear %.1f yd'%(d['result'],T,d.get('walk_yd',-1),d.get('patrol_sec',-1),d.get('patrol_clear_yd',-1))
            if ty=='engaged' and d.get('spawn_id')==11000565 and j=='-': j='%.0f'%T
        print(f.split('/')[-2],'key',i,'|',', '.join(ans) or 'no row (no wait needed or not asked)','|',reg,'| 11000565 joins',j)
