"""lib.py: the set's reader. T = a key's seconds from its first row on map 2825."""
import sqlite3,json,math,bisect,collections as C
TMP='/home/accoleon/.claude-personal/jobs/25936b7b/tmp/'
KEYS={'aa':1,'ab':2,'ac':3,'ad':4,'ba':5,'bb':6,'bc':7,'bd':8}
def con(s='qz'): return sqlite3.connect(f'file:{TMP}{s}.sqlite?mode=ro&immutable=1',uri=True)
def start(db,r=2): return db.execute("select min(t) from event where run_id=? and map=2825",(r,)).fetchone()[0]
def encs(db,inst,r=2): return db.execute("select id,name,opened_ms,ended_ms,result from encounter where run_id=? and instance_id=? order by opened_ms",(r,inst)).fetchall()
def players(db,inst,r=2):
    out={}
    for g,n,role,sp in db.execute("select distinct guid,name,role,spec from encounter_player where encounter in (select id from encounter where run_id=? and instance_id=?)",(r,inst)):
        out[g]=({250:'Blood',65:'Holy',71:'Arms',262:'Ele',261:'Sub'}.get(sp,str(sp)))
    return out
def pos(db,g,a,b,r=2): return [x for x in db.execute("select t,x,y from event where run_id=? and guid=? and t between ? and ? and x is not null order by t",(r,g,a,b)) if x[1]]
def at(P,t):
    i=bisect.bisect_left([p[0] for p in P],t)
    if not P: return None
    if i==0: return P[0][1:]
    if i==len(P): return P[-1][1:]
    a,b=P[i-1],P[i]; f=(t-a[0])/max(1,b[0]-a[0]); return (a[1]+(b[1]-a[1])*f,a[2]+(b[2]-a[2])*f)
