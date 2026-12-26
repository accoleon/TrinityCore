"""Nature's Swiftness 378081 of the Restoration bots: uses, and how many came with a member at 80% or below. nsbots.py DB:RUN ..."""
import sys,json,sqlite3
for a in sys.argv[1:]:
    p,run=a.rsplit(':',1); d=sqlite3.connect(f'file:{p}?mode=ro',uri=True)
    for k,i,s,rt in d.execute('select id,instance_id,started_ms,route from keystone_run where run_id=?',(run,)).fetchall():
        for g,n in d.execute('select guid,name from keystone_member where keystone_run=? and spec=264',(k,)).fetchall():
            u=sorted({t for t, in d.execute("select t from event_row where run_id=? and instance_id=? and guid=? and type='cast' and payload like '%\"spell\":378081,%'",(run,i,g))}); u=[t for j,t in enumerate(u) if j==0 or t-u[j-1]>2000]
            low=[d.execute('select min(100*hp/max_hp) from member_sample where run_id=? and instance_id=? and t between ? and ? and hp>0 and max_hp>0',(run,i,t-1000,t+100)).fetchone()[0] for t in u]
            print(n,'uses',len(u),'with a member at 80% or below',sum(x is not None and x<=80 for x in low),'lowest health',low)
