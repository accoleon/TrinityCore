"""sides.py FILE.sqlite...: the stretches a member below 60 % stands across the shelter's edge from its healer: who is inside, whether it is held (rooted aura 1310414 younger than its hold), the healer's distance to it, how long, what it lost, and whether the healer moved."""
import sqlite3,sys,collections as C,bisect,statistics as S
A=1309951
for f in sys.argv[1:]:
    c=sqlite3.connect(f); R=[]
    for q,i,z in c.execute('select id,instance_id,started_ms from keystone_run').fetchall():
        M={g:(r,n) for g,r,n in c.execute('select guid,role,name from keystone_member where keystone_run=?',(q,))}; h=[g for g,r in M.items() if r[0]=='healer'][0]
        ev={g:sorted((t,w!=2) for t,w in c.execute('select t,what from member_aura where guid=? and spell=?',(g,A))) for g in M}
        on=lambda g,t:(lambda j:ev[g][j][1] if j>=0 else False)(bisect.bisect_right(ev[g],(t,True))-1)
        if not any(ev.values()): continue
        a=min(v[0][0] for v in ev.values() if v); b=max(v[-1][0] for v in ev.values() if v)
        H=c.execute('select t,x,y,hp,max_hp from member_sample where guid=? and t between ? and ? order by t',(h,a,b)).fetchall(); HT=[x[0] for x in H]
        for g in M:
            if g==h: continue
            cur=None
            hits=c.execute('select t,100.0*(health_removed+absorbed)/max_hp,killed from damage_taken where guid=? and t between ? and ? and max_hp>0',(g,a,b+3000)).fetchall()
            for t,x,y,hp,m in c.execute('select t,x,y,hp,max_hp from member_sample where guid=? and t between ? and ? and max_hp>0 order by t',(g,a,b)):
                p=100*hp/m; bad=0<p<60 and on(g,t)!=on(h,t)
                if bad:
                    j=max(0,bisect.bisect_right(HT,t)-1); d=((x-H[j][1])**2+(y-H[j][2])**2)**.5/100
                    if not cur: cur=dict(i=i,n=M[g][1],s=(t-z)/1000,t=t,inn='member in' if on(g,t) else 'healer in',d=d,x=x,y=y,p=p,role=M[g][0])
                    cur['e']=t; cur['mv']=max(cur.get('mv',0),((x-cur['x'])**2+(y-cur['y'])**2)**.5/100); cur['low']=min(cur.get('low',100),p)
                elif cur:
                    cur['lost']=sum(q for tt,q,_ in hits if cur['t']<=tt<=t); cur['dead']=any(k for tt,_,k in hits if cur['t']<=tt<=t+600); R.append(cur); cur=None
    R=[r for r in R if r['e']-r['t']>=400]
    print(f,'stretches',len(R),'deaths',sum(r['dead'] for r in R),C.Counter((r['inn'],r['dead']) for r in R),'median s',S.median((r['e']-r['t'])/1000 for r in R) if R else '','median yd',S.median(r['d'] for r in R) if R else '')
    for r in R:
        if r['dead'] or r['low']<25: print('  ',r['i'],r['n'],r['role'],round(r['s'],1),r['inn'],'yd %.0f'%r['d'],'for %.1f s'%((r['e']-r['t'])/1000),'moved %.0f'%r['mv'],'from %.0f low %.0f lost %.0f'%(r['p'],r['low'],r['lost']),'DEAD' if r['dead'] else '')
