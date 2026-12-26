"""stalls.py ARCHIVE [UNTIL]: per party the stalls of the server (1000 ms and more between two consecutive rows of member_sample, damage_taken and damage_done), the deaths within 6 s after one apart
from the others, and Sentinel of Winter's pull (its first fight row, as an encounter's row is written at the fight's end only); deaths after it are left out. Then Fisher's exact p of the keys with a death against i1903ur's (stalls' deaths out in both: 6 of 14)."""
import sys,json,sqlite3,math
c=sqlite3.connect(f'file:{sys.argv[1]}?mode=ro',uri=True);cut=int(sys.argv[2])*1000 if len(sys.argv)>2 else 2000000
bad=n=0;B={}
for k,run,ins,a,b,route in c.execute('select id,run_id,instance_id,started_ms,ended_ms,route from keystone_run order by instance_id').fetchall():
    M=dict(c.execute('select guid,name from keystone_member where keystone_run=?',(k,)));G=','.join(map(str,M));b=min(b or a+cut,a+cut)
    z=c.execute('select min(begin_ms) from creature_combat x join unit u on u.id=x.unit where x.run_id=? and x.instance_id=? and u.name="Sentinel of Winter" and begin_ms>?',(run,ins,a)).fetchone()[0]
    e=min(b,z) if z else b
    ts=sorted({t for q in('member_sample','damage_taken','damage_done') for t, in c.execute(f'select t from {q} where run_id={run} and guid in ({G}) and t between {a} and {e}')})
    g=[(y,y-x) for x,y in zip(ts,ts[1:]) if y-x>=1000]
    D=[(t,M[q]) for t,q in c.execute(f"select t,guid from event_row where run_id={run} and guid in ({G}) and feature='death' and type='died' and t between {a} and {e} order by t")]
    st=[((t-a)//1000,m) for t,m in D if any(t-6000<=x<=t+300 for x,_ in g)];ot=[((t-a)//1000,m) for t,m in D if ((t-a)//1000,m) not in st]
    n+=1;bad+=bool(ot);B.setdefault(route,[]).append(bool(ot))
    print(f"{next(iter(M.values()))[-2:]} {route} boss {'-' if not z else (z-a)//1000} | stalls {[((t-a)//1000,d) for t,d in g]} | deaths after one {st} | other deaths {ot}")
def fisher(x,n,y,m):
    h=lambda i:math.comb(n,i)*math.comb(m,x+y-i)/math.comb(n+m,x+y)
    p=h(x);return sum(h(i) for i in range(max(0,x+y-m),min(n,x+y)+1) if h(i)<=p*(1+1e-9))
print('keys with another death',bad,'of',n,{r:f'{sum(v)}/{len(v)}' for r,v in B.items()})
if len(sys.argv)>4: print(f'Fisher against {sys.argv[3]} of {sys.argv[4]}: p {fisher(bad,n,int(sys.argv[3]),int(sys.argv[4])):.2f}')
