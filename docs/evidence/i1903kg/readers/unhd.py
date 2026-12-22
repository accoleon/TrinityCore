"""unhd.py DB: the dummy bots of the last run: Mortal Strikes within 3.5 s of a Bladestorm and pressed ones, by enemies struck in the same 40 ms"""
import sqlite3,sys,json,collections as C
db=sqlite3.connect('file:%s?mode=ro'%sys.argv[1],uri=True); run=db.execute("select max(run_id) from event").fetchone()[0]
for g,n in db.execute("select guid,name from bot where name like 'Tretrarreiq%'").fetchall():
    r=[(t,json.loads(p)) for t,p in db.execute("select t,payload from event where run_id=? and guid=? and feature='damage' and type='done' order by t",(run,g))]
    bs=[t for t,d in r if d['spell']==50622]; ms=[t for t,d in r if d['spell']==12294]; Z=C.Counter(); i=0
    while i<len(ms):
        k=sum(0<=t-ms[i]<40 for t in ms[i:]); Z['Bladestorm' if any(abs(t-ms[i])<450 for t in bs) else 'pressed',k]+=1; i+=k
    if r: print(n,'(ability, enemies struck): strikes',dict(Z))
