"""first.py SET: per key every member's first shelter/entry rows and its place against the edge of the winds' area when the first one crosses it."""
import sys,sqlite3,json,collections as C
E=(0.45399,0.89101,-2978.3)
past=lambda x,y:x*E[0]+y*E[1]-E[2]
for db in sys.argv[1:]:
    c=sqlite3.connect(f'file:{db}/{db}.sqlite?mode=ro',uri=True)
    for kid,ins,s,run in c.execute('select id,instance_id,started_ms,run_id from keystone_run').fetchall():
        M={g:(n,sp,ro) for g,n,sp,ro in c.execute('select guid,name,spec,role from keystone_member where keystone_run=?',(kid,))}
        if not M: continue
        X={}
        for g in M:
            for t,x,y in c.execute('select t,x,y from member_sample where run_id=? and guid=? and t>=? order by t',(run,g,s)):
                if 4400<x/100<4600 and past(x/100,y/100)>=0: X[g]=(t-s)/1000;break
        print(db,next(iter(M.values()))[0][-2:],sorted((round(t,1),M[g][1]) for g,t in X.items()))
