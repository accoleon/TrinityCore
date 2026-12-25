import sqlite3,json,sys
c=sqlite3.connect('file:%s?mode=ro'%sys.argv[1],uri=True); run=int(sys.argv[2]); inst=int(sys.argv[3]); a,b=float(sys.argv[4]),float(sys.argv[5]); feats=sys.argv[6].split(',')
s=c.execute('select started_ms from keystone_run where run_id=? and instance_id=?',(run,inst)).fetchone()[0]
last=None;n=0
for t,g,f,ty,p in c.execute(f"select t,guid,feature,type,payload from event_row where run_id=? and instance_id=? and t between ? and ? and feature in ({','.join('?'*len(feats))}) order by t",(run,inst,s+a*1000,s+b*1000,*feats)):
    d=json.loads(p); d={k:v for k,v in d.items() if v not in ('',None,0,False) and k not in ('group','instance_id')}
    l=f"{g} {f}/{ty} {json.dumps(d)[:int(sys.argv[7]) if len(sys.argv)>7 else 260]}"
    print(round((t-s)/1000,1),l)
