import sqlite3,json,math,bisect,collections as C
q=sqlite3.connect('file:/home/accoleon/wowmidnight/stacks/active/i1903my/logs/worldserver/bots-events.sqlite?mode=ro',uri=True)
run=q.execute('select max(run_id) from event').fetchone()[0]
g=q.execute("select guid from event where run_id=? and payload like '%1752%' and guid in(select guid from bot where name='Tethoumy') limit 1",(run,)).fetchone()[0]
v=[(t/1000,json.loads(p)) for t,p in q.execute("select t,payload from event where run_id=? and guid=? and feature='rotation' and type='cast_verified' order by t",(run,g))]
f=[x for x in v if x[1].get('target_entry')==225982 or x[1]['spell'] in(185313,121471)]
G=[(round(b[0]-a[0],1)) for a,b in zip(f,f[1:])]
print('window s',round(f[-1][0]-f[0][0]),'casts',len(f),C.Counter(x[1]['spell'] for x in f).most_common(9)); print('longest gaps',sorted(G)[-6:])
