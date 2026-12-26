"""lead.py DB [SEC]: the seconds before each join of the patrolling Spirit of Hunger 11000565 in the second gather: how near each member stands
to it, and the rows of the lane that leads the members' ways."""
import sqlite3,sys,json,math,bisect,collections
db=sys.argv[1]; SEC=int(sys.argv[2]) if len(sys.argv)>2 else 14
c=sqlite3.connect(f'file:{db}?mode=ro',uri=True)
PX,PY=None,None
for k,run,inst,st,route,level in c.execute('select id,run_id,instance_id,started_ms,route,level from keystone_run order by id').fetchall():
    M={g:(n,s) for g,n,s in c.execute('select guid,name,spec from keystone_member where keystone_run=?',(k,))}
    gs=','.join(map(str,M))
    # the patrol's unit: a Spirit of Hunger that walks (its samples or its way rows name the spawn)
    rows=c.execute(f"select t,guid,type,payload from event_row where run_id=? and guid in ({gs}) and subsystem='Group' and feature='way' and t between ? and ? order by t",(run,st,st+260000)).fetchall()
    J=[json.loads(l) for l in open(sys.argv[3])] if len(sys.argv)>3 else []
    for j in [j for j in J if j['key']==k and j['spawn']==11000565 and j['s']<260]:
        b=j['b']; x,y=j['p'][0],j['p'][1]
        print(f"== key {k} route {route} +{level} join {j['s']} s at ({x:.0f},{y:.0f}) first target {j['target']} near {j['near']} blow {j['blow']}")
        P=collections.defaultdict(list)
        for g,t,px,py,f in c.execute(f'select guid,t,x,y,flags from member_sample where run_id=? and guid in ({gs}) and t between ? and ? order by t',(run,b-SEC*1000,b+1500)): P[g].append((t,px/100,py/100))
        for g in M:
            print('  ',M[g][0].ljust(12),M[g][1],' '.join(f"{(p[0]-b)/1000:.0f}:{math.hypot(p[1]-x,p[2]-y):.0f}" for p in P[g][::2]))
        for t,g,ty,p in rows:
            if b-SEC*1000-6000<=t<=b+500:
                p=json.loads(p); print('     ',round((t-b)/1000,1),M[g][0],p.get('result'),p.get('walk'),p.get('spawn_id'),p.get('entry'),'patrol' if p.get('patrol') else '','r',p.get('radius_yd'),'at',p.get('at_yd'),'cre',p.get('creature_yd'),'goal',round(p.get('goal_x',0)),round(p.get('goal_y',0)),'ms',p.get('ms'))
