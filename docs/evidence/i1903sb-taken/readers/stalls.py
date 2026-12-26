import sqlite3,sys,pickle
T='/home/accoleon/.claude-personal/jobs/dfafac33/tmp/'
P={'sb':'../bots-events.sqlite'}
wiped={'rt4':108,'rt5':85,'rt9':121,'rl1':103,'rl2':104,'rm6':102}
for tag,p in P.items():
    d=sqlite3.connect(f'file:{p}?mode=ro',uri=True)
    for k,i,st,rn in d.execute("select id,instance_id,started_ms,run_id from keystone_run where route='log-24460440'").fetchall():
        ts=sorted({t for q in('damage_done','damage_taken','heal_done') for t,in d.execute(f'select distinct t from {q} where run_id=? and instance_id=? and t between ? and ?',(rn,i,st+35000,st+130000))})
        g=[(b-a,(a-st)/1000) for a,b in zip(ts,ts[1:])]
        big=[(x,round(y,1)) for x,y in g if x>=500]
        print(tag,k,'WIPE at %s'%wiped[tag+str(k)] if tag+str(k) in wiped else '','ticks',len(ts),'gaps over 300 ms',sum(x>=300 for x,_ in g),'over 500',big[:14])
