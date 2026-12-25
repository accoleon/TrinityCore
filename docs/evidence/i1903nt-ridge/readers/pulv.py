# Pulverize: every member's distance to the caster through the 4 s cast, hits, and what kept those hit. usage: pulv.py DB RUN
import sys,sqlite3,json,collections as C,statistics as S
d=sqlite3.connect(f"file:{sys.argv[1]}?mode=ro",uri=True); run=int(sys.argv[2]); SP=1240280
own=C.Counter(); casts=0; hits=C.Counter(); D=C.defaultdict(list); H=C.defaultdict(list); why=C.Counter(); rows=[]
for inst,st in d.execute("select instance_id,started_ms from keystone_run where run_id=?",(run,)).fetchall():
    M=d.execute("select m.guid,m.name,m.role from keystone_member m join keystone_run k on k.id=m.keystone_run where k.run_id=? and k.instance_id=?",(run,inst)).fetchall()
    for t,p in d.execute("select t,payload from event_row where run_id=? and json_extract(payload,'$.instance_id')=? and type='enemy_cast_begin' and payload like '%\"spell\":1240280%'",(run,inst)).fetchall():
        j=json.loads(p); cx,cy=j['caster_x'],j['caster_y']; casts+=1
        for g,n,role in M:
            pos=lambda dt:(lambda r:None if not r or r[2]&0 else ((r[0]/100-cx)**2+(r[1]/100-cy)**2)**.5)(d.execute("select x,y,flags,hp from member_sample where run_id=? and guid=? and t between ? and ? order by abs(t-?) limit 1",(run,g,t+dt*1000-600,t+dt*1000+600,t+dt*1000)).fetchone())
            v=[pos(k) for k in(0,1,2,3,4)]
            h=d.execute("select t,health_removed*100.0/max_hp,killed from damage_taken where run_id=? and guid=? and spell=? and t between ? and ?",(run,g,SP,t+3000,t+5500)).fetchone()
            hz=[(round((a-t)/1000,1),json.loads(q)) for a,q in d.execute("select t,payload from event_row where run_id=? and guid=? and type='hazard' and t between ? and ? and payload like '%1240280%'",(run,g,t-200,t+4500))]
            D[role].append(v)
            if h:
                hits[role]+=1; H[role].append(v); last=hz[-1][1] if hz else {}
                key=(role,'rooted' if any(q[1].get('rooted') for q in hz) else 'free', last.get('chosen'),last.get('own_why'))
                why[key]+=1; rows.append((inst,round((t-st)/1000),n[:7],role,[None if a is None else round(a) for a in v],round(h[1]),h[2],[(a,q.get('chosen'),q.get('own_why'),q.get('late'),round(q.get('path_yd') or 0),q.get('close')) for a,q in hz][:4]))
print('casts',casts,'hits',dict(hits)); f=lambda L:[round(S.median([v[k] for v in L if v[k] is not None]),1) for k in range(5)] if L else None
for r in D: print(r,'members',len(D[r]),'median yd at 0..4 s',f(D[r]),'within 13 yd at begin',sum(v[0] is not None and v[0]<13 for v in D[r]),'| those hit',f(H[r]))
for k,v in why.most_common(): print(v,k)
for r in rows: print(r)
