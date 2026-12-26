import sqlite3,json,sys,math,collections as C
def op(p): return sqlite3.connect(f"file:{p}?mode=ro",uri=True)
def keys(db):
    R=db.execute("select max(run_id) from keystone_run").fetchone()[0]; o=[]
    for kid,inst,st,route,lvl in db.execute("select id,instance_id,started_ms,route,level from keystone_run where run_id=?",(R,)).fetchall():
        M={g:(n,r,s) for g,n,r,s in db.execute("select guid,name,role,spec from keystone_member where keystone_run=?",(kid,))}
        o.append((kid,inst,st,route,lvl,M))
    return R,o
