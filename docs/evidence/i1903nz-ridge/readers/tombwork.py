# each damage dealer in the 6 s after a wave of Glacial Tombs lands: casts, damage, creatures within 8 yd of it and yards to the nearest one, ours beside the logs'. usage: tombwork.py DB RUN [v]
import sqlite3,sys,json,pickle,collections as C,statistics as S
E='/home/accoleon/wowmidnight-runtime/evidence/'; vb=len(sys.argv)>3
MEL={'Warrior-Arms','Rogue-Subtlety','Shaman-Enhancement','Hunter-Survival','Rogue-Outlaw',71,261,263,255,260}
def show(name,B):
    print('##',name)
    for k,v in sorted(B.items(),key=str): print(f"  {k!s:34s} n {len(v):3d} casts {S.median(x[0] for x in v):4.1f} damage {S.median(x[1] for x in v):5.0f}k/s tombs {S.median(x[2] for x in v):4.0f}k/s creatures struck {S.median(x[3] for x in v)} nearest {S.median(x[4] for x in v):4.1f} yd, within 8 yd {S.median(x[5] for x in v)}")
refs={r['run']:r for r in pickle.load(open(E+'i1903nm-spirit/work/refs.pkl','rb'))}; K=pickle.load(open('casts.pkl','rb')); B=C.defaultdict(list)
for run,k in K.items():
    r=refs[run]; st=sorted(v['ev'][0][0] for v in r['U'].values() if v['entry']==246591 and v['ev']); g=[]
    for t in st:
        if not g or t-g[-1]>6: g.append(t)
    for t in g:
        crea=[]
        for q,v in r['U'].items():
            if v['entry']==246591: continue
            e=[e for e in v['ev'] if t-3<=e[0]<=t+3 and e[6] is not None]
            if e: e=min(e,key=lambda e:abs(e[0]-t)); crea.append((e[6]/100,e[7]/100))
        for p,(sp,ro) in k['pl'].items():
            if ro!='dps': continue
            cs=[c for c in k['casts'] if c[1]==p and t<=c[0]<t+6 and c[3]=='cast' and c[2]!=1]; ev=[(e[1],v['entry'],q) for q,v in r['U'].items() for e in v['ev'] if e[4]==p and t<=e[0]<t+6]
            ps=[c for c in k['casts'] if c[1]==p and c[4] is not None and abs(c[0]-t)<4]
            if not ps or not crea: continue
            c=min(ps,key=lambda c:abs(c[0]-t)); ds=sorted(((x-c[4]/100)**2+(y-c[5]/100)**2)**.5 for x,y in crea)
            B[sp].append((len({(c[0],c[2]) for c in cs}),sum(e[0] for e in ev)/6e3,sum(e[0] for e in ev if e[1]==246591)/6e3,len({e[2] for e in ev}),ds[0],sum(x<=8 for x in ds)))
show('logs',B)
d=sqlite3.connect(f"file:{sys.argv[1]}?mode=ro",uri=True); run=int(sys.argv[2]); B=C.defaultdict(list); F=C.defaultdict(list)
for kid,inst,st0 in d.execute("select id,instance_id,started_ms from keystone_run where run_id=?",(run,)).fetchall():
    tb=[t for _,t in d.execute("select c.unit,min(c.t) from creature_sample c join unit u on u.id=c.unit where c.run_id=? and c.instance_id=? and u.entry=246591 group by 1 order by 2",(run,inst))]; g=[]
    for t in tb:
        if not g or t-g[-1]>6000: g.append(t)
    M=d.execute("select guid,spec,name from keystone_member where keystone_run=? and role='dps'",(kid,)).fetchall()
    for t in g:
        crea={u:(x/100,y/100) for u,x,y in d.execute("select c.unit,c.x,c.y from creature_sample c join unit u on u.id=c.unit where c.run_id=? and c.instance_id=? and c.t between ? and ? and u.entry<>246591 and c.hp>0 and u.guid like 'Creature%' and exists(select 1 from creature_combat q where q.run_id=c.run_id and q.unit=c.unit and q.begin_ms<=? and (q.end_ms is null or q.end_ms>=?))",(run,inst,t-600,t+600,t,t))}
        for m,sp,n in M:
            p=d.execute("select x/100.0,y/100.0,hp from member_sample where run_id=? and guid=? and t between ? and ? order by abs(t-?) limit 1",(run,m,t-700,t+1500,t)).fetchone()
            if not p or not p[2] or not crea: continue
            ds=sorted(((x-p[0])**2+(y-p[1])**2)**.5 for x,y in crea.values())
            ca=d.execute("select count(*) from event_row where run_id=? and guid=? and feature='rotation' and type='cast_verified' and t between ? and ?",(run,m,t,t+6000)).fetchone()[0]
            ev=d.execute("select d.amount,u.entry,d.target from damage_done d join unit u on u.id=d.target where d.run_id=? and d.guid=? and d.t between ? and ?",(run,m,t,t+6000)).fetchall()
            row=(ca,sum(e[0] or 0 for e in ev)/6e3,sum(e[0] or 0 for e in ev if e[1]==246591)/6e3,len({e[2] for e in ev}),ds[0],sum(x<=8 for x in ds)); B[sp].append(row)
            F['melee' if sp in MEL else 'ranged','no cast' if not ca else 'casts','near' if ds[0]<=8 else 'far'].append(row)
            if vb and (row[1]<150): print(inst,round((t-st0)/1000),sp,m,[round(x,1) for x in row])
show('ours',B); show('ours by place',F)
