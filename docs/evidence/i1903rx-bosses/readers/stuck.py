"""share of the time from squall landing (16) to the spike (25): tank walk_in events, detoured moves, boss distance from squall cast place at the spike, struck/wipe"""
import sys,sqlite3,json,math
from dl import fights
for db in sys.argv[1].split(','):
    d=sqlite3.connect(f'../db/{db}.sqlite')
    for eid,run,inst,a,e,res,ks in list(fights(d,3208)):
        g=d.execute("select guid from keystone_member where keystone_run=? and role='tank'",(ks[0],)).fetchone()
        if not g: continue
        B=d.execute("select t,c.x/100.0,c.y/100.0 from creature_sample c join unit u on u.id=c.unit where run_id=? and instance_id=? and u.entry=244100 and t between ? and ? order by t",(run,inst,a,e)).fetchall()
        at=lambda t:min(B,key=lambda q:abs(q[0]-(a+t*1000)))[1:]
        ev=[((t-a)/1000,ty,json.loads(p)) for t,ty,p in d.execute("select t,type,payload from event_row where guid=? and run_id=? and t between ? and ? and type in('arena_walk_in','move','escape','hazard')",(g[0],run,a,e))]
        st=[(t-a)/1000 for t, in d.execute('select t from damage_taken where run_id=? and instance_id=? and spell=1235641 and t between ? and ?',(run,inst,a,e))]
        for c in range(4):
            z=63.1*c
            if (z+30)*1000>e-a: break
            w=[t for t,ty,p in ev if ty=='arena_walk_in' and z+16<t<z+26]
            m=[(t,p) for t,ty,p in ev if ty=='move' and p.get('why')=='tank_at' and z+16<t<z+26]
            out=[1 for t,p in m if math.hypot(p['dest_x']-4582,p['dest_y']+5210)>29]
            left=next((t-z for t in [z+16+i*.5 for i in range(80)] if math.dist(at(t),at(z+13))>8),None)
            print(db,'i%d'%inst,ks[2],res,'c%d'%c,'walk_in',len(w),'moves',len(m),'way outside arena',len(out),'boss leaves the squalls at',left,'struck',len([s for s in st if z+16<s<z+63]))
