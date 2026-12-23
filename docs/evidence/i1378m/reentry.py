import sqlite3,json,math,sys
c=sqlite3.connect(sys.argv[1]);pat=sys.argv[2]
for g,n in c.execute("select guid,name from bot where name glob ? order by name",(pat,)).fetchall():
    ev=[(t,f+'.'+k,x or 0,y or 0,json.loads(j)) for t,f,k,x,y,j in c.execute("select t,feature,type,x,y,payload from event where guid=? order by id",(g,))]
    seen={}
    for i,(t,k,x,y,j) in enumerate(ev):
        if k=='avoid.hazard' and j.get('source')=='Gravity Well' and j['what']=='ground':
            key=(round(j['hazard_x'],1),round(j['hazard_y'],1))
            if key in seen:
                print('==',n,t%10**7,'since first',t-seen[key])
                for t2,k2,x2,y2,j2 in ev[max(0,i-60):i+4]:
                    if t2<t-1300 or k2 in('damage.done','damage.white','heal.done','heal.taken'):continue
                    if k2=='damage.taken' and j2.get('spell')!=1255854:continue
                    s=' '.join(f'{q}={v:.1f}' if isinstance(v,float) else f'{q}={v}' for q,v in j2.items() if q in('what','caller','why','spell','target_yd','reach_yd','held_ms','reason','gate','owner','asker','move_x','spot_x','spot_y','areas','active_type'))
                    print(f'  {t2-t:6d} {k2:26} d={math.hypot(x2-key[0],y2-key[1]):5.1f} {s}'[:200])
            else: seen[key]=t
