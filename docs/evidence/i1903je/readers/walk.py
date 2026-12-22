"""walk.py DB RUN PKL SFX MEMBER FROM TO: a member's movement events with place and yards to the tank"""
import sys; sys.path.insert(0,'rd')
from common import *
import math
db,run,pk,s,m,a,b=sys.argv[1:8]; a=float(a);b=float(b)
c=sqlite3.connect(f'file:{db}?mode=ro',uri=True); P=pickle.load(open(pk,'rb'))[s]; T=P['T']; g=P['guid'][m]
tk=sorted((x[0],x[2],x[3]) for x in P['pos'] if x[1]=='tank')
for t,f,y,p,x,yy in c.execute("select t,feature,type,payload,x,y from event where run_id=? and guid=? and t between ? and ? order by t,id",(int(run),g,T+a*1000,T+b*1000)):
    k=f+'.'+y; d=json.loads(p)
    if f in('damage','heal','metrics','facing','consumable','cooldown') or k in('rotation.cast_verified','rotation.cast_unverified') : continue
    q=(t-T)/1000; u=min(tk,key=lambda r:abs(r[0]-q))
    print(round(q,1),k,f"[{x:.0f},{yy:.0f} {math.dist((x,yy),u[1:]):.0f}yd]" if x else '',{h:(round(v,1) if isinstance(v,float) else v) for h,v in d.items() if h in('what','spell','why','owner','caller','result','reason','state','step','chosen','until_ms','held_ms','dst_x','dst_y','spot_x','spot_y','target','walk','d2','source','leg_cause','kind','end','lost')})
