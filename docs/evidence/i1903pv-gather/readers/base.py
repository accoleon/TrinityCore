import sqlite3,json,sys,collections as C,statistics as S
DB=sys.argv[1] if len(sys.argv)>1 and sys.argv[1].endswith('.sqlite') else 'pj.sqlite'
d=sqlite3.connect('file:'+DB+'?mode=ro',uri=True)
rn=d.execute('select max(run_id) from keystone_run').fetchone()[0]
SP={268:'Brew',65:'HPal',62:'Arc',261:'Sub',266:'Demo'}
K=[]
for k,inst,st in d.execute('select id,instance_id,started_ms from keystone_run where run_id=? order by id',(rn,)).fetchall():
    m={SP[s]:g for g,s in d.execute('select guid,spec from keystone_member where keystone_run=?',(k,))}
    K.append((inst,st,m))
