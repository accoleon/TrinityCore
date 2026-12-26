"""lastsecond.py FILE [LIST]: members that come nearer into a flagged circle (point strikes: announced impacts and cast_spots) in its last second, and by which order.
The circles are the bots' own rows (centre, radius, cast_left_ms); a member is in it within radius + 1.5 yd. Places are the member samples (every 0.5 s in a fight) and the distance its own rows of the circle give , and the place of its rows of the features that hold its own (a pull's row holds the stand's)."""
import os,sqlite3,sys,json,math,bisect,collections
c=sqlite3.connect(f'file:{sys.argv[1]}?mode=ro',uri=True); lst=len(sys.argv)>2
FIGHT=os.environ.get('FIGHT')   # only this boss's fights
nm=dict(c.execute('select guid,name from bot')); ks={}; inst=collections.defaultdict(list)
for k,i,r,s,e in c.execute('select id,instance_id,run_id,started_ms,coalesce(ended_ms,started_ms+2100000) from keystone_run'):
    gs=[g for g,in c.execute('select guid from keystone_member where keystone_run=?',(k,))]
    if FIGHT:
        b=c.execute("select c.begin_ms,c.end_ms from creature_combat c join unit u on u.id=c.unit where c.run_id=? and c.instance_id=? and u.name=? and c.begin_ms>=? and c.end_by='killed'",(r,i,FIGHT,s)).fetchone()
        if not b: continue
        s,e=b
    circ={}; own=[]
    for t,g,p in c.execute(f"select t,guid,payload from event_row where feature='avoid' and type='hazard' and guid in ({','.join(map(str,gs))}) and t between ? and ?",(s,e)):
        p=json.loads(p)
        if not p.get('hazard_x') or not (p.get('point') or p['what']=='strike_hold'): continue
        left=p.get('cast_left_ms') if p['what']!='strike_hold' else p.get('lands_in_ms')
        if left is None or left<0: continue
        key=(p['spell_id'],round(p['hazard_x'],1),round(p['hazard_y'],1),round((t+left)/2500))
        for d in(-1,0,1):
            if (*key[:3],key[3]+d) in circ: key=(*key[:3],key[3]+d); break
        own.append((t,g,p['hazard_yd']+1.5,p['hazard_x'],p['hazard_y'])) if p.get('hazard_yd') is not None else None
        circ.setdefault(key,[]).append((t,t+left,p['radius'],p.get('spell') or ''))
    for g in gs:
        pos=[(t,x/100,y/100) for t,x,y in c.execute('select t,x,y from member_sample where guid=? and t between ? and ?',(g,s,e))]
        pos+=[(t,x,y) for t,x,y in c.execute("select t,x,y from event_row where guid=? and x is not null and feature in ('rotation','avoid','steer','owner','facing') and t between ? and ?",(g,s,e))]
        pos.sort(); T=[q[0] for q in pos]
        for (sp,hx,hy,_),v in circ.items():
            land=v[-1][1]; r=v[0][2]+1.5
            a=bisect.bisect_left(T,land-1500); b=bisect.bisect_right(T,land-20)
            w=[(t,math.hypot(x-hx,y-hy)) for t,x,y in pos[a:b]]
            # The member's own rows of this circle tell its distance as well; what it did before the circle was announced is no entry.
            w=sorted(w+[(q,h) for q,gg,h,xx,yy in own if gg==g and land-1500<q<land-20 and abs(xx-hx)<.1 and abs(yy-hy)<.1]); w=[q for q in w if q[0]>=v[0][0]-60]
            if len(w)<2: continue
            out=[i for i,q in enumerate(w) if q[1]>r]
            ent=[i for i in range(1,len(w)) if w[i][1]<=r and w[i-1][1]>r and w[i][0]>=land-1000]
            if not ent: continue
            t0=w[ent[-1]][0]
            ev=[(x,fe,ty,json.loads(p)) for x,fe,ty,p in c.execute("select t,feature,type,payload from event_row where guid=? and t between ? and ? and ((feature='steer' and type='leg') or (feature='avoid') or (feature='encounter' and type='move_ability') or (feature='controller' and type='order' and payload like '%accepted%') or (feature='rotation' and type='cast_verified')) order by t",(g,t0-900,t0+30))]
            hit=c.execute('select damage from damage_taken where guid=? and spell=? and t between ? and ?',(g,sp,land-300,land+900)).fetchone()
            legs=[x for x in ev if x[1]=='steer']; last=legs[-1][3].get('caller') if legs else None
            inst[(sp,v[0][3],last,bool(hit))].append((nm[g],round((land-s)/1000,1),'left ms',land-t0,'nearest',round(min(q[1] for q in w),1),'r',r,[(x[0]-t0,x[1],x[2],x[3].get('caller') or x[3].get('what') or x[3].get('name') or x[3].get('kind') or x[3].get('spell')) for x in ev][-7:]))
print(sys.argv[1],'entries',sum(map(len,inst.values())))
for k,v in sorted(inst.items(),key=lambda x:-len(x[1])):
    print(f'  {len(v):3d}',*k)
    if lst:
        for q in v: print('      ',*q)
