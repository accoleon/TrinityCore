import sqlite3,json,collections
c=sqlite3.connect("file:/home/accoleon/wowmidnight-runtime/stacks/active/i1903gh/logs/worldserver/bots-events.sqlite?mode=ro",uri=True); nm=dict(c.execute("select guid,name from bot"))
for run in (12,14):
    P={}
    for t,g,p in c.execute("select t,guid,payload from event where run_id=? and feature='pull' and type='prepull' order by t",(run,)):
        if json.loads(p)['result']=='pull': P.setdefault(nm[g][-2:],t)
    R=collections.Counter(); C=collections.Counter()
    for t,p in c.execute("select t,payload from event where run_id=? and type='deadly' order by t",(run,)):
        p=json.loads(p); s=p['member'][-2:]
        if s in P and 0<t-P[s]<180000 and any(x in p.get('drivers','') for x in ('1235129','1234021')): R[p['member'][:2]]+=1; C['cast_bar' if 'cast_bar' in p['drivers'] else 'timeline']+=1
    n=collections.Counter()
    for t,p in c.execute("select t,payload from event where run_id=? and feature='timeline' and type='entry' and payload like '%\"state\":\"added\"%'",(run,)):
        p=json.loads(p)
        if p['spell'] in (1235129,1234021): n[(p['source'],p.get('target_count'))]+=1
    print(run,dict(R),dict(C),dict(n))
