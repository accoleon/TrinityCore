import sqlite3, json, sys, math
db=sqlite3.connect('file:'+sys.argv[1]+'?mode=ro', uri=True)
enc=int(sys.argv[2]); name=sys.argv[3]
O,E=db.execute("select opened_ms, ended_ms from encounter where id=?",(enc,)).fetchone()
G=db.execute("select guid from bot where name=?",(name,)).fetchone()[0]
rows=db.execute("select t,x,y,type,payload from event where guid=? and t between ? and ? and x is not null order by t",(G,O-5000,E)).fetchall()
mov=0;still=0
for i,(t,x,y,ty,p) in enumerate(rows):
    if ty not in ('cast_verified','cast_unverified') or json.loads(p).get('spell')!=1449: continue
    prev=[r for r in rows if t-1200<=r[0]<=t-500]
    nxt=[r for r in rows if t+300<=r[0]<=t+1000]
    m=0
    if prev: m=max(m,math.hypot(x-prev[0][1],y-prev[0][2]))
    if nxt: m=max(m,math.hypot(x-nxt[-1][1],y-nxt[-1][2]))
    if m>0.5: mov+=1
    else: still+=1
print(name,'AE moving',mov,'still',still)
