"""late.py DB..: every member that stood 5 s and more in a wind of the ridge: seconds in it, lowest health in it, whether it died"""
import sys,sqlite3,json,os,collections as C
sys.path.insert(0,os.path.dirname(__file__))
from windlib import *
for f in sys.argv[1:]:
    c=sqlite3.connect(f'file:{f}?mode=ro',uri=True); R=c.execute('select max(run_id) from keystone_run').fetchone()[0]; o=C.defaultdict(list)
    for k,i,s in c.execute('select id,instance_id,started_ms from keystone_run where run_id=?',(R,)).fetchall():
        for g,ro in c.execute('select guid,role from keystone_member where keystone_run=?',(k,)).fetchall():
            T=[t for t, in c.execute('select t from damage_taken where run_id=? and guid=? and spell=1252825 order by t',(R,g))]
            G=[]
            for t in T:
                if G and t-G[-1][-1]<4000: G[-1].append(t)
                else: G.append([t])
            for q in G:
                if len(q)>=5:
                    lo=c.execute('select min(hp*100/max_hp) from member_sample where run_id=? and guid=? and t between ? and ?',(R,g,q[0],q[-1]+500)).fetchone()[0]
                    o[ro].append((len(q),lo,round((q[0]-s)/1e3)))
    print(f,{r:sorted(v,reverse=True) for r,v in o.items()})
