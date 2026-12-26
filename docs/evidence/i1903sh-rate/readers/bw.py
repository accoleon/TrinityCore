from sh import *
import json
db,key,a,z=sys.argv[1:5]; s=[o for o in load_ours(db) if o.name==key][0]; d=sqlite3.connect(f'file:{db}?mode=ro',uri=True)
for t,g,ty,p in d.execute("select t,guid,type,payload from event_row where run_id=? and instance_id=? and feature='controller' and type in ('burst_window','burst_schedule') and t between ? and ? order by t",(s.run,s.inst,s.st+float(a)*1000,s.st+float(z)*1000)): print(round((t-s.st)/1000,1),ty,p[:700])
