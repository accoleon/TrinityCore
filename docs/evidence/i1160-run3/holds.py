import sqlite3, sys
db, run = sys.argv[1], int(sys.argv[2])
c = sqlite3.connect('file:'+db+'?mode=ro', uri=True)
rows = c.execute("select guid, t from event where run_id=? and feature='door' and type='cut' and json_extract(payload,'$.door_spawn')=224816 order by guid, t", (run,)).fetchall()
spans=[]; cur=None
for g,t in rows:
    if cur and cur[0]==g and t-cur[2] <= 10000: cur[2]=t
    else:
        if cur: spans.append(cur)
        cur=[g,t,t]
if cur: spans.append(cur)
# hold end: the bot's next row at a position >2 yd from its position at the last cut
out=[]
for g,a,b in spans:
    p=c.execute("select x,y from event where guid=? and t=? limit 1",(g,b)).fetchone()
    nxt=c.execute("select t from event where guid=? and t>? and map=33 and ((x-?)*(x-?)+(y-?)*(y-?))>4 order by t limit 1",(g,b,p[0],p[0],p[1],p[1])).fetchone()
    out.append(((nxt[0] if nxt else b)-a)/1000.0)
out.sort()
print(f"run {run}: cut clusters {len(out)}, hold seconds (first cut -> moved 2 yd) {[round(x,1) for x in out]}")
