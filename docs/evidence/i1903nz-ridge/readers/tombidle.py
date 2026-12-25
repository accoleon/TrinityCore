# the seconds of the 6 s after a tomb wave in which a damage dealer begins no spell and none is under way, by spec, distance and gather, with the rows of those seconds. usage: tombidle.py DB RUN
import sqlite3,sys,json,collections as C
d=sqlite3.connect(f"file:{sys.argv[1]}?mode=ro",uri=True); run=int(sys.argv[2]); T=C.Counter(); R=C.Counter(); END={'collapse_begin','collapsed','wipe','stop','draw_failed','nothing_to_gather'}
for kid,inst,st0 in d.execute("select id,instance_id,started_ms from keystone_run where run_id=?",(run,)).fetchall():
    tb=[t for _,t in d.execute("select c.unit,min(c.t) from creature_sample c join unit u on u.id=c.unit where c.run_id=? and c.instance_id=? and u.entry=246591 group by 1 order by 2",(run,inst))]; g=[]
    for t in tb:
        if not g or t-g[-1]>6000: g.append(t)
    ch=[(t,json.loads(p)['result']) for t,p in d.execute("select t,payload from event_row where run_id=? and instance_id=? and feature='pull' and type='chain' order by t",(run,inst))]
    for m,sp in d.execute("select guid,spec from keystone_member where keystone_run=? and role='dps'",(kid,)).fetchall():
        for t in g:
            on=False
            for e,r in ch:
                if e>t+2000: break
                on=True if r in('begin','regroup','stand_plan','stand') else False if r in END else on
            S=d.execute("select (t-?)/1000,x/100.0,y/100.0,hp,spell from member_sample where run_id=? and guid=? and t between ? and ?",(t,run,m,t,t+5999)).fetchall()
            c=[(a-t)/1000 for a, in d.execute("select t from event_row where run_id=? and guid=? and feature='rotation' and type in('cast_verified','cast_unverified') and t between ? and ?",(run,m,t-1500,t+6000))]
            E=C.defaultdict(set)
            for a,f,y,p in d.execute("select t,feature,type,payload from event_row where run_id=? and guid=? and t between ? and ?",(run,m,t,t+5999)):
                j=json.loads(p); E[(a-t)//1000].add((f,y,str(j.get('what') or j.get('why') or j.get('kind') or j.get('result') or '')[:44],str(j.get('spell') or j.get('reason') or '')[:30]))
            for q,x,y,hp,cs in S:
                if not hp: T[sp,'dead']+=1; continue
                if on: T[sp,'gather']+=1; continue
                if any(q-.6<=z<q+1 for z in c) or cs: T[sp,'casts']+=1; continue
                w=d.execute("select min((c.x/100.0-?)*(c.x/100.0-?)+(c.y/100.0-?)*(c.y/100.0-?)) from creature_sample c where c.run_id=? and c.instance_id=? and c.t between ? and ? and c.hp>0",(x,x,y,y,run,inst,t+q*1000-500,t+q*1000+500)).fetchone()[0]
                k='near' if w is not None and w<=(64 if sp in(71,261,263) else 1600) else 'far'; T[sp,k]+=1
                for z in E[q]: R[(sp,k)+z]+=1
for sp in sorted({k[0] for k in T}): n=sum(v for k,v in T.items() if k[0]==sp); print(sp,n,{k[1]:f"{v/n:.2f}" for k,v in sorted(T.items(),key=lambda z:-z[1]) if k[0]==sp}); [print('     ',v,z[1:]) for z,v in R.most_common(9000) if z[0]==sp and v>=.09*(T[sp,z[1]] or 1) and v>5][:0]; [print('     ',v,z[1:]) for z,v in [r for r in R.most_common(9000) if r[0][0]==sp][:7]]
