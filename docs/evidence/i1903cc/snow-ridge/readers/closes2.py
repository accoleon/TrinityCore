from common import *
RN=int(sys.argv[1]); n=0; H=Counter()
for k in keys(LIVE,RN):
    g=[g for g,(a,r) in k.members.items() if a.startswith('Goug')][0]; tk=[g for g,(a,r) in k.members.items() if r=='tank'][0]
    tw=[t for t, in k.q("select begin_ms from creature_combat c join unit u on u.id=c.unit where c.run_id=? and c.instance_id=? and u.entry=246591 order by 1",RN,k.inst)]
    for t,p in k.q("select t,payload from event_row where run_id=? and guid=? and payload like '%prison_close%' and type='posture' order by t",RN,g):
        j=json.loads(p); land=[x for x in tw if t<=x<t+12000]; r=[]
        for s in (0,1,2,3,4,5,6):
            P=[k.q("select x,y from member_sample where run_id=? and guid=? and t between ? and ? order by abs(t-?) limit 1",RN,x,t+s*1000-700,t+s*1000+700,t+s*1000) for x in(g,tk)]
            Q=k.q("select s.x,s.y from creature_sample s join unit u on u.id=s.unit where s.run_id=? and s.instance_id=? and u.entry=241869 and s.t between ? and ? order by abs(s.t-?) limit 1",RN,k.inst,t+s*1000-900,t+s*1000+900,t+s*1000)
            D=lambda a,b:round(((a[0][0]-b[0][0])**2+(a[0][1]-b[0][1])**2)**.5/100) if a and b else None
            r.append((D(P[0],Q),D(P[1],Q)))
        H['landed within 12 s' if land else 'no tomb in 12 s']+=1
        ow=k.q("select type,payload from event_row where run_id=? and guid=? and feature in('owner','spacing','shelter','avoid') and t between ? and ? order by t limit 40",RN,g,t+100,t+5000)
        s=[]
        for ty,q in ow:
            q=json.loads(q); s.append(':'.join(str(q.get(a)) for a in('owner','asker','caller','what','result','why','spell') if q.get(a)))
        n+=1
        if n<=12: print(k.suf,round(k.s(t),1),'yd',round(j['distance']),'prison in',j['prison_ms'],'tomb after',round((land[0]-t)/1000,1) if land else None,'(shaman,tank) to Avatar by second',r,'|',list(dict.fromkeys(s))[:6])
print(dict(H))
