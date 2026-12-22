import sqlite3,json,sys
c=sqlite3.connect("file:/tmp/hc/p3.sqlite?mode=ro",uri=True);n=dict(c.execute("select guid,name from bot"));K={}
for t,g,f,ty,p in c.execute("select t,guid,feature,type,payload from event where run_id=2 and ((feature='run' and type='keystone') or (feature='pull' and type in('chain','capacity','leftover','engaged','walk_plan'))) order by t"):
    if g not in n: continue
    s=n[g][-2:];d=json.loads(p)
    if ty=='keystone':
        if d['result']=='running':K.setdefault(s,t)
        continue
    if s not in K:continue
    a=(t-K[s])/1000
    if a>75: continue
    if ty=='chain' and d['result'] in('stand_patrol','stand_patrol_none','stand_plan','begin','regroup','stand','gathered'): print(s,round(a,1),ty,{k:v for k,v in d.items() if k not in('group','instance','difficulty')})
    if ty=='capacity' and d['result']=='decide': print(s,round(a,1),ty,{k:v for k,v in d.items() if k in('chosen','route_pulls','patrols','reason','ceiling','seconds','kill_sec','proj_kill')},list(d)[:60] if s=='ta' else '')
    if ty=='engaged' and d.get('spawn_id')==11000504: print(s,round(a,1),ty,d)
