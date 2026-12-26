"""The scene: scene_slows.py DB RUN: every order that answers a slow and what it did, the run speed waves, and Bots.log lines are not needed."""
import sqlite3,json,sys
c=sqlite3.connect(f'file:{sys.argv[1]}?mode=ro',uri=True); run=int(sys.argv[2])
N=dict(c.execute('select guid,name from bot')) 
for t,g,ty,p in c.execute("select t,guid,type,payload from event_row where run_id=? and type in ('root_free','root_order','run_slowed','root_wave') order by t",(run,)):
    d=json.loads(p); print(t,N.get(g,g),ty,{k:v for k,v in d.items() if k not in ('guid','bot')})
