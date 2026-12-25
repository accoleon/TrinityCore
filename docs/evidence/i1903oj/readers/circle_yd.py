"""How far each circle of the Sentinel that ends in a storm lies from the boss. circle_yd.py SERVER.LOG DB RUN"""
import re,sys,sqlite3,math
c=sqlite3.connect(f'file:{sys.argv[2]}?mode=ro',uri=True); run=int(sys.argv[3])
S={}; C=[]; first=None
for l in open(sys.argv[1],errors='replace'):
    m=re.search(r'\[(\d+)\] Sentinel of Winter \S+ instance (\d+): (.*)',l)
    if not m: continue
    t,i,x=int(m[1]),int(m[2]),m[3]
    if 'spell start 1235656' in x: S.setdefault(i,[]).append(t)
    if 'Shattering Frostspike impact' in x: pass
    q=re.search(r'Rimeshatter at (\S+) (\S+) ends with (\d+) players',x)
    if q: C.append((i,t,float(q[1]),float(q[2]),int(q[3])))
# game time -> wall clock: the kill damage of an empty circle
R=c.execute("select t,instance_id from damage_taken where run_id=? and spell=1263597 order by t",(run,)).fetchall()
off=None
for i,t,x,y,n in C:
    if n==0:
        near=[r for r,k in R if k==i]
        if near: off=min(near,key=lambda r:r)-t if off is None else off
print('offset',off)
u=c.execute("select id from unit where name='Sentinel of Winter'").fetchall(); ids=','.join(str(a) for a, in u)
rows=[]
for i,t,x,y,n in C:
    s=[v for v in S.get(i,[]) if v<=t]
    if not s or t>=s[-1]+12000: continue
    w=t+off
    p=c.execute(f"select x/100.0,y/100.0 from creature_sample where run_id=? and instance_id=? and unit in({ids}) and t between ? and ? order by abs(t-?) limit 1",(run,i,w-3000,w+3000,w)).fetchone()
    d=math.dist(p,(x,y)) if p else -1
    rows.append((n,d,i,(t-s[-1])/1000))
for r in sorted(rows): print(f"members inside {r[0]}: circle's middle {r[1]:.1f} yd from the boss, {max(0,r[1]-10-4):.1f} yd outside the storm's eye at its nearest standing place, instance {r[2]}, ends {r[3]:.1f} s after the storm's cast began")
