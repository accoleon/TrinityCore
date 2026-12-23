import sqlite3,json,sys
c=sqlite3.connect('file:%s?mode=ro'%sys.argv[1],uri=True)
g=c.execute("select guid from bot where name='Lumenhald'").fetchone()[0]
t0=c.execute("select max(t) from event where guid=? and type='enemycast'",(g,)).fetchone()[0]
for t,f,ty,p in c.execute("select t,feature,type,payload from event where guid=? and t>=? and ((feature='damage' and type in('taken')) or type='enemycast' or feature='death' or (feature='damage' and type='done')) order by t limit 60",(g,t0)):
    d=json.loads(p); print(round((t-t0)/1000,2),f,ty,{k:d[k] for k in('source_entry','target_entry','spell','original','damage','amount','killed','hp','entry') if k in d})
