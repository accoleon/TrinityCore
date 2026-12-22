import sqlite3,json,collections,sys
c=sqlite3.connect('file:'+sys.argv[1]+'?mode=ro',uri=True)
print(c.execute("select sql from sqlite_master where name in('event','bot')").fetchall())
n=dict(c.execute("select guid,name from bot"))
C=collections.Counter(); D={}
q="select guid,feature,type,payload from event where payload like '%\"spell\":{}%' and feature in ('rotation','dispel','heal','interrupt','kick')"
for sp in (8004,51886,57994,383013):
    for g,f,ty,p in c.execute(q.format(sp)):
        d=json.loads(p); C[(sp,f,ty,str(d.get('why') or d.get('result') or '')[:60])]+=1; D.setdefault((sp,f,ty),p[:300])
for k,v in sorted(C.items(),key=str): print(k,v)
for k,v in D.items(): print(k,v)
print(c.execute("select feature,type,count(*) from event where feature like '%dispel%' or type like '%dispel%' or feature like '%interr%' or type like '%kick%' or feature like '%kick%' group by 1,2").fetchall())
