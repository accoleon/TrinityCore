import sqlite3,pickle,json
con=sqlite3.connect('file:/home/accoleon/.claude-personal/jobs/25936b7b/tmp/qf.sqlite?mode=ro&immutable=1',uri=True)
from collections import Counter
for x in pickle.load(open('qf.pkl','rb')):
    if x['enc']!=3208 or x['inst']>4: continue
    L=(x['b']-x['a'])/1000; g=','.join(map(str,x['pl'])); c=Counter(); w=Counter()
    for t,guid,p in con.execute("select t,guid,payload from event where run_id=2 and feature='damage' and type='done' and guid in (%s) and t between ? and ?"%g,(x['a'],x['b'])):
        d=json.loads(p); k=d.get('target_entry'); c[(k,d.get('target'))]+=d.get('amount') or 0; w[x['pl'][guid][0]]+=(d.get('amount') or 0)
    dead=[(round((t-x['a'])/1000),x['pl'][q][0]) for t,q in con.execute("select t,guid from event where run_id=2 and type='death' and guid in (%s) and t between ? and ?"%g,(x['a'],x['b']))]
    print(x['inst'],round(L),'M per s',round(sum(c.values())/L/1e6,2),{n:round(v/1e6,1) for (k,n),v in c.most_common(4)},{s:round(v/L/1e3) for s,v in w.items()},'dead',dead)
