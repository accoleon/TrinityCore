"""evs.py RUN SUFFIX FROM TO [feature.type,...|-x,...]: a party's rows in a window of key seconds"""
import sqlite3,json,sys
run,s,a,b=sys.argv[1],sys.argv[2],float(sys.argv[3]),float(sys.argv[4]); F=sys.argv[5].split(',') if len(sys.argv)>5 else None
import os
W=os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
db,r={'7':('run7',5),'8':('run8',6)}.get(run) or (run.split(':')[0],int(run.split(':')[1]))
c=sqlite3.connect(f'file:{W}/{db}.sqlite?mode=ro',uri=True); N=dict(c.execute('select guid,name from bot')); M=[g for g,x in N.items() if x[-2:]==s]
q=','.join(map(str,M)); t0=next(t for t,p in c.execute(f"select t,payload from event where run_id=? and guid in ({q}) and feature='run' and type='keystone' order by t",(r,)) if json.loads(p)['result']=='running')
SK={'damage','heal','rotation','metrics','cooldown','aura','resource'}
for t,g,f,ty,x,y,z,p in c.execute(f"select t,guid,feature,type,x,y,z,payload from event where run_id=? and guid in ({q}) and t between ? and ? order by t,id",(r,t0+a*1000,t0+b*1000)):
    k=f+'.'+ty
    if F and F[0][0]!='-' and k not in F and f not in F: continue
    if (not F or F[0][0]=='-') and (f in SK or k in ('controller.order','pull.stand_pack') or F and (k in F[0][1:].split(',')+F or f in F)): continue
    d=json.loads(p); d.pop('group',None); d.pop('instance_id',None)
    print(f"{(t-t0)/1000:7.1f} {N[g][:4]} ({x or 0:.0f},{y or 0:.0f}) {k} "+' '.join(f'{a}={b}' for a,b in d.items())[:700])
