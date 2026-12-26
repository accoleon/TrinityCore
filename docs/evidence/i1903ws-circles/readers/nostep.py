"""nostep.py FILE [LIST]: walks out of an area ("ground", "front_arc" rows of the hazard layer) after which the member makes no step of 0.5 yd within 0.5 s, by what the rows say."""
import os,sqlite3,sys,json,math,bisect,collections
c=sqlite3.connect(f'file:{sys.argv[1]}?mode=ro',uri=True); lst=len(sys.argv)>2
FIGHT=os.environ.get('FIGHT')   # only this boss's fights
nm=dict(c.execute('select guid,name from bot')); ks={}
for r,g,s,e in c.execute('select k.run_id,m.guid,k.started_ms,coalesce(k.ended_ms,k.started_ms+2100000) from keystone_run k join keystone_member m on m.keystone_run=k.id'): ks[g]=(s,e)
res=collections.Counter(); ex=[]; tot=0; walks=collections.Counter()
if FIGHT:
    ks={g:(b,e) for g,b,e in c.execute("select m.guid,c.begin_ms,c.end_ms from creature_combat c join unit u on u.id=c.unit join keystone_run k on k.run_id=c.run_id and k.instance_id=c.instance_id join keystone_member m on m.keystone_run=k.id where u.name=? and c.begin_ms>=k.started_ms and c.end_by='killed'",(FIGHT,))}
for g,(s,e) in ks.items():
    pos=[]; ev=[]
    for t,x,y,z,fe,ty,p in c.execute('select t,x,y,z,feature,type,payload from event_row where guid=? and t between ? and ? order by t,id',(g,s,e)):
        if x is not None and fe in ('rotation','avoid','steer','owner','facing'): pos.append((t,x,y))
        ev.append((t,fe,ty,p,x,y))
    for tb in ('damage_done','damage_taken'): pos+=[(t,x/100,y/100) for t,x,y in c.execute(f'select t,x,y from {tb} where guid=? and t between ? and ? and x is not null',(g,s,e))]
    pos+=[(t,x/100,y/100) for t,x,y in c.execute('select t,x,y from member_sample where guid=? and t between ? and ?',(g,s,e))]
    pos.sort(); T=[p[0] for p in pos]; ET=[v[0] for v in ev]
    for i,(t,fe,ty,p,x,y) in enumerate(ev):
        if fe!='avoid' or ty!='hazard' or x is None: continue
        p=json.loads(p)
        if p['what'] not in('ground','front_arc'): continue
        if math.hypot(p['spot_x']-x,p['spot_y']-y)<1.5: continue
        tot+=1; name=p.get('spell') or str(p.get('reach_entry')) ; walks[name]+=1
        a,b=bisect.bisect_left(T,t),bisect.bisect_right(T,t+700)
        w=pos[a:b]; later=[q for q in w if q[0]>=t+350]
        if any(math.hypot(q[1]-x,q[2]-y)>=.5 for q in w): continue
        rows=[(v[0]-t,v[1],v[2],json.loads(v[3])) for v in ev[i+1:bisect.bisect_right(ET,t+700)]]
        nx=[q for q in pos[b:b+400] if math.hypot(q[1]-x,q[2]-y)>=.5]; st=(nx[0][0]-t) if nx else 99999
        near=T[b]-t if b<len(T) else 99999
        k=T[bisect.bisect_right(T,t+60)]-t if bisect.bisect_right(T,t+60)<len(T) else 99999
        clear=[r for r in rows if r[1]=='avoid' and r[3].get('what')=='clear']
        fin=[r for r in rows if r[1]=='avoid' and r[3].get('what')=='finish_cast']; leg=[r for r in ev[max(0,i-3):i+4] if r[1]=='steer' and r[2]=='leg' and abs(r[0]-t)<30]
        cast=[r for r in rows if r[1] in('rotation','cooldown') and r[2]=='cast']; died=[r for r in rows if r[1]=='death']
        if died and died[0][0]<500: why='died within 0.5 s'
        elif clear and clear[0][0]<500: why='area gone or left within 0.5 s'
        elif p.get('rooted'): why='rooted'
        elif fin: why='finishes a cast: '+fin[0][3]['why']
        elif not later and k>500: why='no row for 0.5 s (server stall)'
        elif not leg: why='no walk ordered'
        elif cast: why='a spell cast in the 0.7 s after it'
        else: why='other'
        res[why]+=1; ex.append((why,nm[g],round((t-s)/1000,1),name,'cast '+str([r[3].get('spell') for r in cast][:3]),'steps after ms',st,p['chosen'],[(r[0],r[1],r[2],r[3].get('what') or r[3].get('why') or '') for r in rows if r[1] not in('metrics','controller')][:6]))
print(sys.argv[1],'walks',tot,'without a step',sum(res.values())); 
for k,v in res.most_common(): print(f'  {v:4d} {k}')
if lst:
    for r in sorted(ex): print(*r)
