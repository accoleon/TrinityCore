"""falls.py FILE.sqlite...: falls below 25 % health (members but the tank, one in 10 s): where in the key, across the shelter's edge from the healer or not, and Razor Dive's first own answer."""
import sqlite3,sys,collections as C,bisect,statistics as S
A=1309951; IM={65:[642],261:[31224]}; CD={642:210,31224:85}
for f in sys.argv[1:]:
    c=sqlite3.connect(f); T=C.Counter(); keys=0; mins=0; imm=[]; per=C.Counter()
    for q,i,z,e in c.execute('select id,instance_id,started_ms,ended_ms from keystone_run').fetchall():
        keys+=1; M={g:(r,s,n) for g,r,s,n in c.execute('select guid,role,spec,name from keystone_member where keystone_run=?',(q,))}; h=[g for g,r in M.items() if r[0]=='healer'][0]
        e=e or c.execute('select max(t) from damage_done where instance_id=?',(i,)).fetchone()[0] or z; mins+=(e-z)/60000
        ev={g:sorted((t,w!=2) for t,w in c.execute('select t,what from member_aura where guid=? and spell=?',(g,A))) for g in M}
        on=lambda g,t:(lambda j:ev[g][j][1] if j>=0 else False)(bisect.bisect_right(ev[g],(t,True))-1)
        for g in M:
            if M[g][0]=='tank': continue
            last=-1e9; p0=100
            for t,hp,m in c.execute('select t,hp,max_hp from member_sample where guid=? and t between ? and ? and max_hp>0 order by t',(g,z,e)):
                p=100*hp/m
                if p0>=25>p and t-last>10000:
                    s=(t-z)/1000; w='gather 1-2 (<240 s)' if s<240 else 'to 800' if s<800 else 'ridge 800-1010' if s<1010 else 'later'
                    T[w,'apart' if on(g,t)!=on(h,t) else 'same']+=1; last=t; per[i]+=1
                p0=p
            for t,hp in c.execute('select t,hp+0 from damage_taken where killed>0 and guid=?',(g,)):
                r=c.execute('select hp,max_hp from member_sample where guid=? and t<? order by t desc limit 1',(g,t-900)).fetchone()
                for b in IM.get(M[g][1],[]):
                    pr=[x for x, in c.execute('select t from member_aura where guid=? and spell=? and what=0 and t<=?',(g,b,t))]
                    if not pr or t-max(pr)>CD[b]*1000: imm.append((M[g][2],round((t-z)/1000),b,'health 1 s before %.0f'%(100*r[0]/r[1])))
    print(f,'keys',keys,'falls',sum(T.values()),'a key minute %.3f'%(sum(T.values())/mins),dict(T),'most in one key',per.most_common(4)); print('   died with an immunity ready:',imm)
