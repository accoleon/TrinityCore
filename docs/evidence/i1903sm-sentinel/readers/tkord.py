import sqlite3,sys,json
from dl import fights
db,inst,lo,hi=sys.argv[1],int(sys.argv[2]),float(sys.argv[3]),float(sys.argv[4])
d=sqlite3.connect(f'file:../db/{db}.sqlite?mode=ro',uri=True)
F=[f for f in fights(d,3208) if f[2]==inst][0]; eid,run,inst,a,e,res,ks=F
who=sys.argv[5] if len(sys.argv)>5 else 'tank'
q="select guid from keystone_member where keystone_run=?"+(" and role='tank'" if who=='tank' else '')
for g, in d.execute(q,(ks[0],)).fetchall():
  for t,f,ty,p in d.execute("select t,feature,type,payload from event_row where run_id=? and guid=? and t between ? and ? order by t",(run,g,a+lo*1000,a+hi*1000)):
    p=json.loads(p)
    if who=='tank' and (f in('avoid','encounter','steer','way','owner','tank','spacing','strike') or ty=='order' and p.get('kind')=='tank') or who=='soak' and (f=='encounter' and ty in('soak','arena_walk_in','arena_in','soak_move','walk') or ty=='order' and p.get('kind')=='soak'):
        print('%.2f'%((t-a)/1000),str(g)[-4:],f,ty,{k:(round(v,1) if isinstance(v,float) else v) for k,v in p.items() if v not in('',0,None,False) and k not in('party','bot','bot_name','party_id','id','order_id','caster')})
