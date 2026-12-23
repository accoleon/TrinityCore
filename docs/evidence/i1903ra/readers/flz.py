import sqlite3,sys
exec(open('/tmp/ra/flo.py').read().split("for db in")[0])
db,s,step=sys.argv[1],sys.argv[2],int(sys.argv[3])
c=sqlite3.connect(f'file:{T}{db}.sqlite?mode=ro',uri=True)
n={g:x for g,x in c.execute('select guid,name from bot') if x[-2:]==s and x[:4] in MEM}
R=int(sys.argv[4]) if len(sys.argv)>4 else 2;G=','.join(map(str,n))
ts=[t for t,in c.execute(f"select t from event where run_id=? and guid in({G}) and feature='damage' and type in('done','taken') and payload like '%244889%'",(R,))]
a,b=min(ts)-8000,max(ts)+3000
z={}
for t,g,x,y,zz in c.execute(f"select t,guid,x,y,z from event where run_id=? and guid in({G}) and t between ? and ? and z is not null order by t",(R,a,b)): z.setdefault((t-a)//(1000*step),{})[MEM[n[g][:4]]]=(round(x),round(y),round(zz))
for q in sorted(z): print(q*step-8,z[q])
