"""Healer by 30 s: casts a minute, raw, effective, seconds in motion, damage taken by the party. Logs, then ours of the same route."""
import sys,math,collections,json,sqlite3
src=open('/tmp/nh/logs.py').read().split('def log(r)')[0]; exec(src)
DB,RUN=sys.argv[1],int(sys.argv[2]); W=30
def line(tag,rows): print(f"{tag:26s}",' | '.join(rows))
for r in ('24953478','23351536','24460440','23320902','27677950'):
    x=ref(r); h=(x.by_role('healer') or x.by_role('heal'))[0]; f=lambda e:x.fs(e['timestamp'])
    H=[e for e in x.events('Healing','Friendlies',-5,260,check=False) if e.get('sourceID')==h]
    allH=[e for e in x.events('Healing','Friendlies',-5,260,check=False)]
    C=[e for e in x.events('Casts','Friendlies',-5,260,check=False) if e.get('sourceID')==h and e['type']=='cast' and e['abilityGameID']!=1]
    B=[e for e in x.events('Casts','Friendlies',-5,260,check=False) if e.get('sourceID')==h and e['type']=='begincast']
    T=[e for e in x.events('DamageTaken','Friendlies',-5,260,check=False)]
    tr=sorted(cor.tracks(x)[h]); out=[]
    for a in range(0,240,W):
        w=lambda E:[e for e in E if a<=f(e)<a+W]
        p=[q for q in tr if a<=q[0]<a+W]; mv=sum(min(2,q[0]-o[0]) for o,q in zip(p,p[1:]) if math.dist(o[1:3],q[1:3])/max(.1,q[0]-o[0])>2)
        out.append(f"c{len(w(C))*60//W:3d} r{sum(e.get('amount',0)+e.get('overheal',0) for e in w(H))/W/1e3:4.0f} e{sum(e.get('amount',0) for e in w(H))/W/1e3:4.0f} o{sum(e.get('amount',0) for e in w(allH))/W/1e3-sum(e.get('amount',0) for e in w(H))/W/1e3:4.0f} m{100*mv/W:3.0f} t{sum(e.get('amount',0) for e in w(T))/W/1e3:4.0f}")
    line('log '+r,out)
    c=sqlite3.connect('file:%s?mode=ro'%DB,uri=True)
    for kid,inst,st in c.execute('select id,instance_id,started_ms from keystone_run where run_id=? and route=?',(RUN,'log-'+r)).fetchall():
        hl=[g for g, in c.execute("select guid from keystone_member where keystone_run=? and role like '%heal%'",(kid,))][0]; out=[]
        cs=[t for t,p in c.execute("select t,payload from event_row where run_id=? and guid=? and feature='rotation' and type in ('cast','cast_verified')",(RUN,hl)) if '"what":"not_cast"' not in p and '"what"' not in p]
        for a in range(0,240,W):
            lo,hi=st+a*1000,st+(a+W)*1000
            raw,eff=c.execute('select sum(amount),sum(effective) from heal_done where instance_id=? and run_id=? and guid=? and t between ? and ?',(inst,RUN,hl,lo,hi)).fetchone()
            tot=c.execute('select sum(effective) from heal_done where instance_id=? and run_id=? and t between ? and ?',(inst,RUN,lo,hi)).fetchone()[0] or 0
            tk=c.execute('select sum(health_removed) from damage_taken where instance_id=? and run_id=? and t between ? and ?',(inst,RUN,lo,hi)).fetchone()[0] or 0
            p=c.execute('select t/1000.0,x/100.0,y/100.0 from member_sample where run_id=? and guid=? and t between ? and ? order by t',(RUN,hl,lo,hi)).fetchall()
            mv=sum(min(2,q[0]-o[0]) for o,q in zip(p,p[1:]) if math.dist(o[1:3],q[1:3])/max(.1,q[0]-o[0])>2)
            out.append(f"c{sum(lo<=t<hi for t in cs)*60//W:3d} r{(raw or 0)/W/1e3:4.0f} e{(eff or 0)/W/1e3:4.0f} o{(tot-(eff or 0))/W/1e3:4.0f} m{100*mv/W:3.0f} t{tk/W/1e3:4.0f}")
        line(f'  ours i{inst}',out)
