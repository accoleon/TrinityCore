# damage of a key by creature in 10 s steps between two seconds.   gather3.py DB INSTANCE FROM TO
import sqlite3,sys,collections
d=sqlite3.connect(f"file:{sys.argv[1]}?mode=ro",uri=True); i,lo,hi=int(sys.argv[2]),int(sys.argv[3]),int(sys.argv[4])
run,st=d.execute("select run_id,started_ms from keystone_run where instance_id=?",(i,)).fetchone(); n=(hi-lo+9)//10
c=collections.defaultdict(lambda:[0]*n)
for t,g,a in d.execute("select t,u.name||' '||substr(u.guid,-4),amount from damage_done x join unit u on u.id=x.target where run_id=? and x.instance_id=? and t between ? and ?",(run,i,st+lo*1000,st+hi*1000-1)): c[g][int((t-st)/1000-lo)//10]+=a or 0
print('million in 10 s from',lo)
for g,x in sorted(c.items()): print(f'  {g:34s}',' '.join(f'{v/1e6:5.1f}' if v else '    .' for v in x))
print('  all'.ljust(36),' '.join(f'{sum(x[k] for x in c.values())/1e6:5.1f}' for k in range(n)))
print('  creatures hit'.ljust(36),' '.join(f'{sum(1 for x in c.values() if x[k]):5d}' for k in range(n)))
