"""Each touch of an Echo (first Spectral Slash 1255577 on a member) and what moved the member in the 2.5 s before. touch.py DB:RUN"""
import sqlite3,sys,json
db,run=sys.argv[1].rsplit(':',1); run=int(run); c=sqlite3.connect(f'file:{db}?mode=ro',uri=True)
for k,i,s,rt in c.execute("select id,instance_id,started_ms,route from keystone_run where run_id=?",(run,)).fetchall():
    M={g:n for g,n in c.execute("select guid,name from keystone_member where keystone_run=?",(k,))}
    last={}
    for t,g,x,y in c.execute("select t,guid,x/100.0,y/100.0 from damage_taken where run_id=? and instance_id=? and spell=1255577 order by t",(run,i)):
        p=last.get(g,-1e9); last[g]=t
        if t-p<2600: continue
        print(f"== {rt} {M.get(g)} {(t-s)/1000:.1f} at ({x:.0f},{y:.0f})")
        for t2,f,ty,p2,ex,ey in c.execute("select t,feature,type,payload,x,y from event_row where run_id=? and instance_id=? and guid=? and t between ? and ? order by t",(run,i,g,t-2500,t+50)):
            d=json.loads(p2) if p2[:1]=='{' else {}
            if (f,ty) in (('avoid','hazard'),('encounter','move'),('encounter','move_ability'),('encounter','walk'),('encounter','soak'),('knockback','started'),('steer','leg'),('spacing','posture'),('rotation','cast_verified')) and d.get('what') not in ('reach_seen','arena_sample'):
                print(f"    {(t2-t)/1000:.1f} ({ex:.0f},{ey:.0f}) {f}.{ty} "+' '.join(f'{a}={d[a]}' for a in ('what','source','why','caller','chosen','name','spell_name','spell','result','hazard_yd','path_yd','spot_x','spot_y','dst_x','dst_y') if a in d and d[a] not in ('',0))[:260])
