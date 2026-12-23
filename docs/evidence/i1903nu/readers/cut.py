import sqlite3,json,pickle
db=sqlite3.connect('file:/home/accoleon/.claude-personal/jobs/25936b7b/tmp/no.sqlite?mode=ro&immutable=1',uri=True)
pulls=[(i,inst,o,e,r) for i,inst,o,e,r in db.execute("select id,instance_id,opened_ms,ended_ms,result from encounter where run_id=3 and name like '%Hoardmonger%'")]
names=dict(db.execute("select guid,name from bot"))
out=[]
for i,inst,o,e,r in pulls:
    pl=[(g,n,s) for g,n,s in db.execute("select guid,name,spec from encounter_player where encounter=?",(i,))]
    gs=[p[0] for p in pl]; suf=pl[0][1][-2:]
    ev=[(t,g,f,ty,json.loads(p),x,y) for t,g,f,ty,p,x,y in db.execute("select t,guid,feature,type,payload,x,y from event where run_id=3 and guid in (%s) and t between ? and ? order by t,id"%','.join(map(str,gs)),(o-60000,e+15000))]
    out.append(dict(id=i,inst=inst,o=o,e=e,r=r,pl=pl,suf=suf,ev=ev,names=names)); print(i,suf,(e-o)/1000,r,pl)
pickle.dump(out,open('hoard.pkl','wb'))
from collections import Counter
seen=set()
for x in out[-1]['ev']:
    if (x[2],x[3]) not in seen: seen.add((x[2],x[3])); print(x[2],x[3],json.dumps(x[4])[:420])
