"""who.py DB:RUN SUFFIX MEMBER FROM TO: one member's place every row and its avoid/encounter/steer/owner rows, seconds of the stretch"""
import sys; from heart import *
P=party(sys.argv[2]); m=sys.argv[3]; a,b=map(float,sys.argv[4:6]); g=next(g for g,n in P['M'].items() if n==m); last=None
for t,f,ty,p,x,y in c.execute("select t,feature,type,payload,x,y from event where run_id=? and guid=? and t between ? and ? order by t,id",(r,g,P['T']+a*1000,P['T']+b*1000)):
    s=(t-P['T'])/1000; k=f+'.'+ty; d=json.loads(p)
    pl='' if (x,y)==last or x is None else f'({x:.1f},{y:.1f})'; last=(x,y)
    if f in('avoid','encounter','steer','owner','spacing','knockback','death') or k in('damage.taken','timeline.enemy_cast_begin','rotation.cast_verified'):
        print(f"{s:6.2f} {pl:<17}{k} "+' '.join(f'{q}={round(v,1) if isinstance(v,float) else v}' for q,v in d.items() if q not in('group','instance_id','order_id'))[:int(sys.argv[6]) if len(sys.argv)>6 else 230])
