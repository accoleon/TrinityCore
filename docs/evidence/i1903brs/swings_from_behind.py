import sqlite3,sys,bisect,math,collections
J='/home/accoleon/.claude-personal/jobs/dfafac33/tmp/'
tot=collections.Counter();rem=collections.Counter(); ent=collections.Counter()
for d in ('zaz','zba','zbb','zbc'):
    c=sqlite3.connect(f'file:{J}{d}.sqlite?mode=ro',uri=True)
    un={i:(e,n) for i,e,n in c.execute('select id,entry,name from unit')}
    for inst,k,st in c.execute('select instance_id,id,started_ms from keystone_run').fetchall():
        r=c.execute("select guid,spec from keystone_member where keystone_run=? and spec in (268,250,66,104,581,73)",(k,)).fetchone()
        if not r: continue
        g,spec=r
        s=c.execute('select t,x,y,o,target,flags from member_sample where guid=? order by t',(g,)).fetchall(); T=[a[0] for a in s]
        rows=c.execute("select t,front,health_removed,health_removed+absorbed>0,max_hp from damage_taken where guid=? and kind='melee' and instance_id=?",(g,inst)).fetchall()
        for t,f,h,l,mh in rows:
            i=bisect.bisect(T,t); 
            if i<1 or i>=len(s): continue
            a,b=s[i-1],s[i]; dt=(b[0]-a[0])/1000 or 1; v=math.hypot(b[1]-a[1],b[2]-a[2])/100/dt
            if f: tot[spec,'front']+=l; rem[spec,'front']+=h/mh; continue
            tgt=un.get(a[4],(0,''))
            kind='moving' if v>1.5 else 'still tomb' if tgt[0]==246591 else 'still other'
            tot[spec,kind]+=l; rem[spec,kind]+=h/mh
            if kind=='still other': ent[tgt]+=1
for k in sorted(tot): print(k,tot[k],round(rem[k],1))
print(ent.most_common(8))
