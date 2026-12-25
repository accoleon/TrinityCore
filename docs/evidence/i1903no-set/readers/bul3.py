import sqlite3,collections,re
db=sqlite3.connect('file:/tmp/nl/w/bots-events.sqlite?mode=ro',uri=True)
run=db.execute('select max(run_id) from keystone_run').fetchone()[0]
print(db.execute("select absorbs from damage_taken where run_id=? and absorbs like '%432607%' limit 5",(run,)).fetchall())
for i,s,k,rt in db.execute("select instance_id,started_ms,id,route from keystone_run where run_id=? and route like '%27677950'",(run,)).fetchall():
    tk=db.execute("select guid from keystone_member where keystone_run=? and role='tank'",(k,)).fetchone()[0]
    H=[]
    for t,g,a in db.execute("select t,guid,absorbs from damage_taken where run_id=? and instance_id=? and t between ? and ? and absorbs like '%432607%' order by t",(run,i,s,s+130000)):
        m=re.search(r'432607\D+(\d+)',a); H.append((round((t-s)/1000,1),g==tk,int(m[1])))
    print(rt,i,'tank k/s',sum(v for t,o,v in H if o)/130e3,'others',sum(v for t,o,v in H if not o)/130e3); print(H[:45])
    b=collections.Counter()
    for t,o,v in H:
        if o: b[int(t//2*2)]+=v
    print(sorted(b.items()))
