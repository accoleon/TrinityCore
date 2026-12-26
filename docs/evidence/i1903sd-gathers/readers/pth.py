import sqlite3,sys
p,k,a,b,step=sys.argv[1],int(sys.argv[2]),float(sys.argv[3]),float(sys.argv[4]),float(sys.argv[5])
d=sqlite3.connect(f'file:../db/{p}.sqlite?mode=ro',uri=True)
rn,i,st=d.execute('select run_id,instance_id,started_ms from keystone_run where id=?',(k,)).fetchone()
mem=dict(d.execute('select guid,spec from keystone_member where keystone_run=?',(k,)))
t=a
while t<b:
    r={}
    for g,x,y,h,m in d.execute('select guid,x,y,hp,max_hp from member_sample where run_id=? and instance_id=? and t between ? and ? order by t',(rn,i,st+t*1000,st+t*1000+999)): r.setdefault(g,(round(x/100),round(y/100),100*h//m if m else 0))
    print(round(t,1),'  '.join(f'{mem.get(g)}:{v[0]},{v[1]} {v[2]}%' for g,v in sorted(r.items(),key=lambda z:str(mem.get(z[0]))))); t+=step
