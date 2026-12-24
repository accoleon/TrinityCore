import sqlite3,sys,json,collections,glob,os
rows=[]
for f in sys.argv[1:]:
    c=sqlite3.connect(f"file:{f}?mode=ro",uri=True)
    try: run=c.execute("select max(run_id) from keystone_run").fetchone()[0]
    except Exception as e: print(f,e); continue
    n=0
    for (kid,i,lv) in c.execute("select id,instance_id,level from keystone_run where run_id=? order by id",(run,)).fetchall():
        mem=[g for g,in c.execute("select guid from keystone_member where keystone_run=?",(kid,))]
        tk=c.execute("select guid from keystone_member where keystone_run=? and role like '%ank%'",(kid,)).fetchone()
        if not tk: continue
        ds=[]
        for g in mem:
            for t, in c.execute("select t from damage_taken where run_id=? and guid=? and killed=1",(run,g)): ds.append((t,g==tk[0]))
        dec=[(t,json.loads(p)) for t,p in c.execute("select t,payload from event_row where run_id=? and guid=? and feature='pull' and type='capacity' and payload like '%\"decide\"%' order by t",(run,tk[0]))]
        for k,(t,q) in enumerate(dec):
            end=min(t+1000*(q["proj_kill_s"]+20), dec[k+1][0] if k+1<len(dec) else 1<<62)
            d=[x for x in ds if t<x[0]<end]
            rows.append((os.path.basename(os.path.dirname(f)) or f,q["chain"],q["chosen"],q["proj_death_chance"],len(d),any(x[1] for x in d),lv)); n+=1
    print(f,n)
def tab(R,name):
    print("==",name)
    for a,b in((0,.05),(.05,.1),(.1,.2),(.2,.3),(.3,.4),(.4,.5),(.5,.56),(.56,.8),(.8,1.01)):
        x=[r for r in R if a<=r[3]<b]
        if x: print(f"{a:.2f}-{b:.2f} n={len(x):4d} projected {sum(r[3] for r in x)/len(x):.2f} seen a death {sum(r[4]>0 for r in x)/len(x):.2f} tank death {sum(r[5] for r in x)/len(x):.2f}")
tab(rows,"all"); tab([r for r in rows if r[1]==1160],"1160"); tab([r for r in rows if r[1]==1230],"1230")
