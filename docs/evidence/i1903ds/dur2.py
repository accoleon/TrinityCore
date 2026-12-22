import sqlite3,json,statistics as st
from collections import Counter,defaultdict
for db,run in(('df.sqlite',3),('dg.sqlite',6)):
  c=sqlite3.connect(db); R=[]; 
  for (name,) in c.execute("select distinct name from e where run_id=? and name like 'Tuf%'",(run,)).fetchall():
    pw=defaultdict(list);tk=defaultdict(list);last=defaultdict(int);other=defaultdict(list);inc=[]
    for t,ty,p in c.execute("select t,type,payload from e where run_id=? and name=? and type in('done','cast_verified','cast_unverified') order by t",(run,name)):
        p=json.loads(p)
        if ty!='done':
            if p['spell'] in(1079,): inc.append(t-(p.get('read_ms') or 300))
            continue
        g=p['target_guid'];last[g]=t
        if p['spell']==285381: pw[g].append(t)
        if p['spell']==1079: tk[g].append(t)
    for g,P in pw.items():
        for i,t in enumerate(P):
            if i and t-P[i-1]<16000: continue
            nx=P[i+1] if i+1<len(P) else 1e18
            if any(t-16000<x<t+14000 for x in inc): continue
            if nx<t+12000 or last[g]<t+11000: continue
            k=[x for x in tk[g] if t<x<nx and x<t+13000]
            if len(k)<4: continue
            per=st.median(b-a for a,b in zip(k,k[1:]))
            R.append((round((k[-1]-t)/1000,2),len(k),round(per/1000,2)))
  R.sort(); print(db,len(R),R[::max(1,len(R)//30)])
