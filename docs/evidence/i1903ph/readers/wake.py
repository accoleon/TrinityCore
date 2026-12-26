# wake.py : per log, how near players stood to the Sentinel of Winter (4587,-5214) before its first event; per our key the first contact beside the nearest member
import sys,sqlite3,math,glob
from lg import load
BX,BY=4587,-5214
for run in sys.argv[1].split(','):
    try: o=load(int(run))
    except Exception as e: print(run,'no',str(e)[:80]); continue
    ids={i for i,a in o['act'].items() if a.get('gameID')==244100}
    f=min(e['s'] for k in (('DamageDone','Friendlies'),('Casts','Enemies'),('DamageDone','Enemies')) for e in o['ev'].get(k,[]) if e.get('targetID') in ids or e.get('sourceID') in ids)
    P=[]
    for k in ('Casts','Friendlies'),('DamageDone','Friendlies'),('Healing','Friendlies'):
        for e in o['ev'].get(k,[]):
            if 'x' in e and f-60<e['s']<f-1:
                i=e['sourceID'] if e.get('resourceActor')==1 else e['targetID']
                if i in o['pl']: P.append((math.hypot(e['y']/100-BX,-e['x']/100-BY),e['s'],o['pl'][i]['spec'],i))
    near=[p for p in P if p[0]<20]
    print(run,'first boss event %.0f'%f,'nearest before %.1f yd at %.1f s before (%s)'%((min(P)[0],f-min(P)[1],min(P)[2]) if P else (0,0,'-')),'events within 20 yd',len(near),'over',('%.0f to %.0f s before'%(f-min(p[1] for p in near),f-max(p[1] for p in near)) if near else '-'))
for db,rn in ('oy.sqlite',2),('ov.sqlite',2):
    d=sqlite3.connect(f'file:{db}?mode=ro',uri=True)
    for kr,inst,route,st in d.execute('select id,instance_id,route,started_ms from keystone_run where run_id=?',(rn,)).fetchall():
        for b,u in d.execute("select begin_ms,unit from creature_combat c join unit u on u.id=c.unit where run_id=? and instance_id=? and entry=244100",(rn,inst)).fetchall():
            h=d.execute("select min(t) from damage_done where run_id=? and instance_id=? and target=? and t>=?",(rn,inst,u,b-3000)).fetchone()[0]
            m=[]
            for g,s in d.execute('select guid,spec from keystone_member where keystone_run=?',(kr,)).fetchall():
                r=d.execute('select x,y from member_sample where guid=? and t<=? order by t desc limit 1',(g,b)).fetchone()
                if r: m.append((round(math.hypot(r[0]/100-BX,r[1]/100-BY),1),s))
            print(db,inst,route,'%.1f'%((b-st)/1000),'first damage %+.1f s'%((h-b)/1000 if h else 99),'members yd',sorted(m))
