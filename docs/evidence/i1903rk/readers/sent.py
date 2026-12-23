"""sent.py: each Sentinel of Winter pull: group rows from 45 s before, the members' yards off the floor (radius 29) a second, the first harm."""
from lib import *
import sys
db=con(sys.argv[1] if len(sys.argv)>1 else 'qz'); ks=start(db)
only=sys.argv[2].split(',') if len(sys.argv)>2 else KEYS
cx,cy=db.execute("select 1,1").fetchone()
CX,CY,R=4571.2,-5228.1,29
for k in only:
    pl=players(db,KEYS[k])
    for e,n,o,c,res in encs(db,KEYS[k]):
        if 'Sentinel' not in n: continue
        print('=====',k,round((o-ks)/1000,1),res,round((c-o)/1000))
        for t,g,f,ty,x,y,p in db.execute("select t,guid,feature,type,x,y,payload from event where run_id=2 and guid in (%s) and subsystem='Group' and t between ? and ? order by t"%','.join(map(str,pl)),(o-int(sys.argv[3])*1000 if len(sys.argv)>3 else o-40000,o+3000)):
            d=json.loads(p); d={a:b for a,b in d.items() if a not in('group','instance','instance_id','kind')}
            print(' %7.1f %-5s %s.%s %s'%((t-o)/1000,pl[g],f,ty,json.dumps(d)[:300]))
