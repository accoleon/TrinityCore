"""apart.py FILE.sqlite...: seconds a member stands on the other side of the shelter's edge (aura 1309951) than its healer, by its health and whether it is held; what it lost and the deaths meanwhile."""
import sqlite3,sys,collections as C,bisect
A=1309951; HELD={1310414}
for f in sys.argv[1:]:
    c=sqlite3.connect(f); T=C.Counter(); keys=0; dead=[]; runs=[]
    for q,i,z,e in c.execute('select id,instance_id,started_ms,ended_ms from keystone_run').fetchall():
        keys+=1; M=dict(c.execute('select guid,role from keystone_member where keystone_run=?',(q,))); nm=dict(c.execute('select guid,name from keystone_member where keystone_run=?',(q,)))
        h=[g for g,r in M.items() if r=='healer'][0]
        ev={g:sorted((t,w!=2) for t,w in c.execute('select t,what from member_aura where guid=? and spell=?',(g,A))) for g in M}
        on=lambda g,t:(lambda j:ev[g][j][1] if j>=0 else False)(bisect.bisect_right(ev[g],(t,True))-1)
        if not ev[h]: continue
        a=min(v[0][0] for v in ev.values() if v); b=max(v[-1][0] for v in ev.values() if v)
        kills=C.defaultdict(list)
        for g,t in c.execute('select guid,t from damage_taken where killed>0 and instance_id=?',(i,)): kills[g].append(t)
        for g in M:
            if g==h: continue
            for t,hp,m in c.execute('select t,hp,max_hp from member_sample where guid=? and t between ? and ? and max_hp>0',(g,a,b)):
                p=100*hp/m
                if p<=0: continue
                x=on(g,t)!=on(h,t); T['all',x]+=.5; 
                if p<=50: T['<=50',x]+=.5
                if p<=25: T['<=25',x]+=.5
        for g,v in kills.items():
            for t in v:
                if g!=h and a<=t<=b: dead.append((i,nm[g],round((t-z)/1000),'APART' if on(g,t-300)!=on(h,t-300) else 'same side'))
    print(f,'keys',keys,'member seconds a key, apart / same side:',{k:(round(T[k,True]/keys,1),round(T[k,False]/keys,1)) for k in('all','<=50','<=25')}); print('  ',dead)
