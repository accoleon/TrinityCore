# each recovery from its start row to its resume: length, stretches of 15 s and more without a damage row of any member, the resume states with their seconds
import sqlite3,sys,json,bisect
c=sqlite3.connect(f"file:{sys.argv[1]}?mode=ro",uri=True); run=int(sys.argv[2])
n=dict(c.execute("select guid,name from bot"))
for s in sys.argv[3].split(','):
    m=[g for g,x in n.items() if x.endswith(s) and x[:4] in('Viad','Kuko','Tufl','Tret','Saed')]; q=",".join(map(str,m))
    o=c.execute(f"select t from event where run_id=? and guid in({q}) and feature='stage' and type='afterboss'",(run,)).fetchone()[0]
    dmg=[r[0] for r in c.execute(f"select t from event where run_id=? and guid in({q}) and feature='damage' and t>=? order by t",(run,o))]
    ev=[(r[0],r[1],json.loads(r[2]),r[3],r[4],r[5]) for r in c.execute(f"select t,type,payload,guid,x,y from event where run_id=? and guid in({q}) and feature='recovery' and t>=? order by t",(run,o))]
    start=None
    for t,ty,p,g,x,y in ev:
        if ty=='start' and start is None: start=t; rows=[]
        if start is not None: rows.append((t,ty,p,g,x,y))
        if ty=='resume' and start is not None:
            if t-start>=60000:
                i,j=bisect.bisect(dmg,start),bisect.bisect(dmg,t); d=[start]+dmg[i:j]+[t]
                quiet=[(round((a-o)/1000),round((b-a)/1000)) for a,b in zip(d,d[1:]) if b-a>=15000]
                print(s,round((start-o)/1000),'-',round((t-o)/1000),f"{(t-start)/1000:.0f} s",'why',{k:v for k,v in p.items() if k in('why','state','reason','waited_ms','held_ms')},'| no damage',quiet)
                for rt,rty,rp,rg,rx,ry in rows:
                    if rty in('resume_state','wipe_hold','wipe_hold_end','arrived','relocated','quiet_fight'):
                        print('     ',round((rt-o)/1000),n[rg][:4],(round(rx),round(ry)),rty,json.dumps({k:v for k,v in rp.items() if k not in('group','instance_id','order_id','wipe','route_points','keystone')})[:int(sys.argv[4])])
            start=None
