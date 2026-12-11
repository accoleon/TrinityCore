import sqlite3, json, sys, math
db=sqlite3.connect('file:'+sys.argv[1]+'?mode=ro', uri=True)
t0,t1=int(sys.argv[2]),int(sys.argv[3]); guid=int(sys.argv[4])
rows=db.execute("select t,x,y,type,payload from event where guid=? and t between ? and ? and x is not null order by t",(guid,t0-5000,t1)).fetchall()
def pos_at(t):
    best=None
    for r in rows:
        if r[0]<=t: best=r
        else: break
    return best
out=[]
for t,x,y,typ,p in rows:
    if typ!='arcane_read': continue
    d=json.loads(p)
    if d['spell']!=44425 or not d['primary']: continue
    prev=pos_at(t-700)
    moved=math.hypot(x-prev[1],y-prev[2]) if prev else -1
    out.append((round((t-t0)/1000,1),d['charges'],d['salvo'],d['damage'],round(moved,1)))
bins={}
for o in out:
    k='mov' if o[4]>0.5 else 'still'
    s='s>=20' if o[2]>=20 else ('s12-19' if o[2]>=12 else 's<12')
    bins.setdefault((k,s),[]).append(o[3])
for k,v in sorted(bins.items()): print(k,len(v),int(sum(v)/len(v)))
for o in out: print(*o)
