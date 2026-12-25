# damage dealers with under 100k a second in the 6 s after tombs land: spec, yards to the tank, engaged creatures within 8 yd, last target line. usage: idle.py DB RUN [v]
import sys,sqlite3,json,collections as C,statistics as S
d=sqlite3.connect(f"file:{sys.argv[1]}?mode=ro",uri=True); run=int(sys.argv[2]); sc=C.Counter(); n=C.Counter(); far=C.defaultdict(list); why=C.Counter()
for kid,inst,st in d.execute("select id,instance_id,started_ms from keystone_run where run_id=?",(run,)).fetchall():
    tb=[t for _,t in d.execute("select c.unit,min(c.t) from creature_sample c join unit u on u.id=c.unit where c.run_id=? and c.instance_id=? and u.entry=246591 group by 1 order by 2",(run,inst))]; g=[]
    for t in tb:
        if not g or t-g[-1]>6000: g.append(t)
    M=d.execute("select guid,name,role,spec from keystone_member where keystone_run=?",(kid,)).fetchall(); tank=[m[0] for m in M if m[2]=='tank'][0]
    for t in g:
        pos=lambda q:d.execute("select x/100.0,y/100.0,hp from member_sample where run_id=? and guid=? and t between ? and ? order by abs(t-?) limit 1",(run,q,t-500,t+2500,t+1000)).fetchone()
        tp=pos(tank)
        for m,nm,ro,sp in M:
            if ro!='dps': continue
            dm=(d.execute("select sum(amount) from damage_done where run_id=? and guid=? and t between ? and ?",(run,m,t,t+6000)).fetchone()[0] or 0)/6e3; p=pos(m)
            if not p or not p[2]: continue
            yd=((p[0]-tp[0])**2+(p[1]-tp[1])**2)**.5 if tp else -1; k='idle' if dm<100 else 'works'; sc[sp,k]+=1; far[sp,k].append(yd)
            if k=='idle':
                ev=[(e,f,y,json.loads(q)) for e,f,y,q in d.execute("select t,feature,type,payload from event_row where run_id=? and guid=? and t between ? and ? order by t",(run,m,t-1500,t+6000))]
                L=[(f"{(e-t)/1000:.1f}",y,q.get('what') or q.get('state') or q.get('why') or '',q.get('target') or q.get('spell_name') or q.get('spell') or '',(q.get('reason') or '')[:60]) for e,f,y,q in ev if f in('target','rotation','gate','cooldown') or (f=='controller' and q.get('kind')=='target')]
                why['no cast' if not any(f=='rotation' and y in('cast_verified','cast') for _,f,y,_ in ev) else 'casts']+=1
                if len(sys.argv)>3: print(inst,round((t-st)/1000),nm[:8],sp,f"{dm:.0f}k/s, tank {yd:.0f} yd",L[:14])
for k,v in sorted(far.items()): print(k,len(v),'yards to the tank median',round(S.median(v)),'over 20 yd',sum(x>20 for x in v))
print(dict(why))
