import sqlite3,pickle,json
from collections import Counter
con=sqlite3.connect('file:/home/accoleon/.claude-personal/jobs/25936b7b/tmp/qf.sqlite?mode=ro&immutable=1',uri=True)
for x in pickle.load(open('qf.pkl','rb')):
    if x['enc']!=3208 or x['inst'] not in (2,4): continue
    g=next(k for k,v in x['pl'].items() if v[0]==71); b=Counter()
    for t,p in con.execute("select t,payload from event where run_id=2 and feature='damage' and type='done' and guid=? and t between ? and ?",(g,x['a'],x['b'])): b[int((t-x['a'])/20000)*20]+=json.loads(p).get('amount') or 0
    print(x['inst'],'Arms k per s by 20 s',{k:round(v/2e4) for k,v in sorted(b.items())})
    for r in con.execute("select t,subsystem,feature,type,substr(payload,1,170) from event where run_id=2 and guid=? and t between ? and ? and (feature like '%death%' or type like '%death%' or type like '%died%' or type like '%resurrect%' or feature like '%resurrect%' or feature like '%battle%')",(g,x['a'],x['b'])): print('  ',round((r[0]-x['a'])/1000),*r[1:])
