import sqlite3,sys,re
exec(open('/tmp/ra/flo.py').read().split("for db in")[0])
db,s,R,a,b,rx=sys.argv[1],sys.argv[2],int(sys.argv[3]),float(sys.argv[4]),float(sys.argv[5]),re.compile(sys.argv[6]); W=int(sys.argv[7])
c=sqlite3.connect(f'file:{T}{db}.sqlite?mode=ro',uri=True)
n={g:x for g,x in c.execute('select guid,name from bot') if x[-2:]==s and x[:4] in MEM}
G=','.join(map(str,n))
t0=min(t for t,in c.execute(f"select t from event where run_id=? and guid in({G}) and feature='damage' and type in('done','taken') and payload like '%244889%'",(R,)))
last={}
for t,g,f,y,p,x,yy,z in c.execute(f"select t,guid,feature,type,payload,x,y,z from event where run_id=? and guid in({G}) and t between ? and ? order by t",(R,t0+a*1000,t0+b*1000)):
    if rx.search(f'{f}.{y}'): print('%.2f'%((t-t0)/1000),MEM[n[g][:4]],(round(x or 0),round(yy or 0),round(z or 0)),f'{f}.{y}',p[:W])
