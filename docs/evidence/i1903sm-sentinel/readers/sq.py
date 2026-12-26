"""every Raging Squall strike: who, when in cycle, where the squalls are, own movement in the 3 s before, orders"""
import sqlite3,sys,json,math,collections as C
from dl import fights
SP={62:'Arcane',65:'HPal',71:'Arms',257:'HPri',261:'Subtl',262:'Elem',264:'RSham',266:'Demo',268:'Brew',104:'Guard',250:'Blood',263:'Enh'}
for db in sys.argv[1].split(','):
    d=sqlite3.connect(f'../db/{db}.sqlite')
    for eid,run,inst,a,e,res,ks in list(fights(d,3208)):
        M=dict(d.execute('select guid,spec from keystone_member where keystone_run=?',(ks[0],)))
        for t,g,sp,hr,ab,mx,k,x,y,src in d.execute('select t,guid,spell,health_removed,absorbed,max_hp,killed,x/100.0,y/100.0,source from damage_taken where run_id=? and instance_id=? and t between ? and ? and spell in (1235641,1235635) order by t',(run,inst,a,e)).fetchall():
            P=d.execute('select t,x/100.0,y/100.0,flags,spell from member_sample where guid=? and run_id=? and t between ? and ? order by t',(g,run,t-3000,t+300)).fetchall()
            sq=[]
            for u, in d.execute('select distinct cs.unit from creature_sample cs join unit u on u.id=cs.unit where cs.run_id=? and cs.instance_id=? and u.entry=244696 and cs.t between ? and ?',(run,inst,t-2500,t+500)).fetchall():
                q=d.execute('select x/100.0,y/100.0 from creature_sample where run_id=? and unit=? and t between ? and ? order by abs(t-?) limit 1',(run,u,t-2500,t+1500,t)).fetchone()
                if q: sq.append(math.hypot(q[0]-x,q[1]-y))
            b=d.execute("select cs.x/100.0,cs.y/100.0 from creature_sample cs join unit u on u.id=cs.unit where cs.run_id=? and cs.instance_id=? and u.entry=244100 and cs.t between ? and ? order by abs(cs.t-?) limit 1",(run,inst,t-2500,t+2500,t)).fetchone()
            ev=[(round((tt-t)/1000,1),f,ty,(lambda p:p.get('reason') or p.get('what') or p.get('why') or '')(json.loads(p)),json.loads(p).get('spell_name') or json.loads(p).get('spell') or '') for tt,f,ty,p in d.execute("select t,feature,type,payload from event_row where guid=? and run_id=? and t between ? and ? and (feature in ('avoid','shelter','encounter','spacing','knockback','steer') or type='order' and payload like '%\"state\":\"accepted\"%')",(g,run,t-3000,t)).fetchall()]
            print(db,'i%d'%inst,ks[2][-8:],ks[1],'%.1f cyc %.1f'%((t-a)/1000,((t-a)/1000)%63.1),SP.get(M.get(g)),sp,'-%d%%%s'%(100*((hr or 0)+(ab or 0))/mx,' DEAD' if k else ''),'boss yd %.0f'%(math.hypot(b[0]-x,b[1]-y) if b else -1),'squalls',sorted(round(v,1) for v in sq)[:4],'moved %.1f'%sum(math.hypot(p[1]-q[1],p[2]-q[2]) for p,q in zip(P,P[1:])),[tuple(v) for v in ev][-7:])
