import sqlite3,json,sys,bisect,math,collections as C
D='/home/accoleon/.claude-personal/jobs/25936b7b/tmp/'
SETS=[('qf',2),('po',2),('no',3)]
BOSS={'Sentinel of Winter':(4582,-5210,29,1236289),'The Hoardmonger':None,'Nalorakk':(4992,-4850,45,None)}
def opendb(s): return sqlite3.connect(f'file:{D}{s}.sqlite?mode=ro&immutable=1',uri=True)
def load():
    for s,r in SETS:
        db=opendb(s)
        for e in db.execute("select id,instance_id,name,opened_ms,ended_ms,result from encounter where run_id=? and map=2825 order by instance_id,opened_ms",(r,)).fetchall():
            pl=db.execute("select guid,name,role,spec from encounter_player where encounter=?",(e[0],)).fetchall()
            yield s,r,db,e,pl
def pos(db,r,g,a,b):
    return db.execute("select t,x,y,z from event where guid=? and run_id=? and t between ? and ? and x is not null order by t",(g,r,a,b)).fetchall()
def at(P,t):
    ts=[p[0] for p in P]; i=bisect.bisect_right(ts,t)-1
    if i<0: return None
    if i+1<len(P) and P[i+1][0]-P[i][0]<4000:
        f=(t-P[i][0])/max(1,P[i+1][0]-P[i][0]); return tuple(P[i][k]+f*(P[i+1][k]-P[i][k]) for k in(1,2,3))
    return P[i][1:]
