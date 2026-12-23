import sqlite3,json,pickle,sys
R="/home/accoleon/wowmidnight-runtime/evidence/i1903pc"
out={}
for s in ("no","nb","mj"):
    c=sqlite3.connect(f"file:{R}/db/{s}.sqlite?mode=ro",uri=True)
    L=[(t,json.loads(p)) for t,p in c.execute("select t,payload from event where run_id=3 and subsystem='Combat' and feature='avoid' and type='hazard' and payload like '%spot_snapshot%' order by t")]
    out[s]=L; print(s,len(L)); print(L[0] if L else None)
pickle.dump(out,open(R+"/snap.pkl","wb"))
