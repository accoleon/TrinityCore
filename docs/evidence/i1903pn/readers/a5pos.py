from lib import db
import bisect
pos={}
def at(g,ms):
    if g not in pos: pos[g]=db.execute("select t,x,y from event where run_id=3 and guid=? and map=2825 and x is not null order by t",(g,)).fetchall()
    T=pos[g];i=bisect.bisect_left(T,(ms,));c=[T[j] for j in(i-1,i) if 0<=j<len(T)]
    b=min(c,key=lambda z:abs(z[0]-ms)); return b if abs(b[0]-ms)<900 else None
