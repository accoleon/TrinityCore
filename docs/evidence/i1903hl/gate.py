"""gate.py DB RUN: the offering uses of every +24 party, s from the key's start, with the pull rows around them"""
import sqlite3,sys,json
from names import names
db,run=sys.argv[1],int(sys.argv[2]);lim=float(sys.argv[3]) if len(sys.argv)>3 else 120
c=sqlite3.connect(f"file:{db}?mode=ro",uri=True);N=names(c,run)
K={}
for t,g,p in c.execute("select t,guid,payload from event where run_id=? and feature='run' and type='keystone' order by t",(run,)):
    d=json.loads(p)
    if d['result']=='running':K[d['instance_id']]=(t,N.get(g,'?')[-2:])
for i,(k,s) in K.items():
    print('==',s,i)
    mem=[g for g,n in N.items() if n.endswith(s)]
    q=','.join(map(str,mem))
    for t,g,f,y,p in c.execute(f"select t,guid,feature,type,payload from event where run_id=? and guid in ({q}) and t between ? and ? and (feature='gate' or (feature='pull' and type in('chain','capacity','engaged')) or (feature='controller' and type='order' and payload like '%\"kind\":\"gate\"%')) order by t,id",(run,k,k+lim*1000)):
        d=json.loads(p)
        if y=='capacity' and d.get('result')!='decide':continue
        if y=='engaged':
            print('  %6.1f %s engaged %s'%((t-k)/1000,N[g][:4],d.get('spawn_id')));continue
        keep={a:b for a,b in d.items() if a in('result','state','reason','why','use_entry','spawn','spawn_id','yd','detour_yd','leads','puller_yd','order_id','bot','step','chain','chosen','leg','summary','errand','proj_kill_s','calls_entry')}
        print('  %6.1f %s %s.%s %s'%((t-k)/1000,N[g][:4],f,y,json.dumps(keep)[:230]))
