"""rowsof.py RUN PARTY GATHER ROLE A B: every movement row of a member"""
from common import *; from stands import gathers
run,s,i,r,a,b=sys.argv[1],sys.argv[2],int(sys.argv[3]),sys.argv[4],float(sys.argv[5]),float(sys.argv[6]); P=[v for k,v in load(run).items() if k[1]==s][0]; ro=roles(P); G={v:g for g,v in ro.items()}; S=gathers(P)[i]['S']
for t,g,k,p,x,y in P['ev']:
    if g!=G[r] or not S+a*1000<=t<=S+b*1000 or k.startswith(('metrics','damage','heal.','target.','timeline','spacing','rotation','cooldown','consum','trinket','loot','facing')): continue
    d=json.loads(p); d={u:(round(v,1) if isinstance(v,float) else v) for u,v in d.items() if u not in('group','instance_id','party','bot','surface_leg','surface_added','dst_z','leg_z','walk_us','walk_steps','dst_shortcut','leg_cause','walk_judged','walk_rejected','target_guid','attempt','replaces','order_id','target_entry')}
    m=at(P,g,t); print('%+.1f (%.0f,%.0f)'%((t-S)/1000,m[0],m[1]),k,str(d)[:400])
