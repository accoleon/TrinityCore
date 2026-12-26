"""shelters.py DB: every cycle of the ridge's hazard in which the tank and the healer were given shelters over 30 yd apart: each pick's second, how it was made, shelter, walk in yards and ms, ms until the wind, spot; and where the member stood"""
import sqlite3,json,math,sys
c=sqlite3.connect(f'file:{sys.argv[1]}?mode=ro',uri=True); R=c.execute('select max(run_id) from keystone_run').fetchone()[0]; n=0
for k,i,s in c.execute('select id,instance_id,started_ms from keystone_run where run_id=? order by instance_id',(R,)).fetchall():
    M={r:g for g,r in c.execute("select guid,role from keystone_member where keystone_run=?",(k,))}; cy={}
    for t,g,p in c.execute("select t,guid,payload from event_row where run_id=? and instance_id=? and feature='shelter' and type='target' order by t",(R,i)):
        p=json.loads(p)
        for r in('tank','healer'):
            if M[r]==g and p.get('spot_x'): cy.setdefault(p['cycle'],{}).setdefault(r,[]).append(((t-s)/1e3,p['via'],p['index'],round(p['path_yd']),p['eta_ms'],p['ms_until_wind'],round(p['spot_x']),round(p['spot_y'])))
    for q,v in sorted(cy.items()):
        if len(v)<2: continue
        n+=1; a,b=v['tank'][-1],v['healer'][-1]; d=math.dist(a[6:],b[6:])
        if d>30:
            print(f'i{i} cycle {q} apart {d:.0f} yd')
            for r in('tank','healer'):
                for x in v[r]: print('    ',r,x,'stood',c.execute('select x/100,y/100 from member_sample where run_id=? and guid=? and t<=? order by t desc limit 1',(R,M[r],s+x[0]*1000)).fetchone())
print('cycles in which both were given a shelter',n)
