import sys; sys.path.insert(0,'/tmp/no')
from fit2 import *
cs=cases(); db={n:sqlite3.connect(f'file:{T}{n}.sqlite?mode=ro',uri=True) for n in('nh','nj','nl')}
R=[]
for c in cs:
    d=db[c['set']]; run=d.execute('select max(run_id) from keystone_run').fetchone()[0]; i=c['inst']
    kid,s=d.execute('select id,started_ms from keystone_run where run_id=? and instance_id=?',(run,i)).fetchone(); t0=s+c['at']*1000
    tk=d.execute("select guid from keystone_member where keystone_run=? and role='tank'",(kid,)).fetchone()[0]
    cc=d.execute('select unit,begin_ms,coalesce(end_ms,9e15) from creature_combat where run_id=? and instance_id=? and begin_ms<? and coalesce(end_ms,9e15)>?',(run,i,t0+80000,t0)).fetchall()
    first=min([b-t0 for u,b,e in cc if b>t0+500] or [9e9])/1000; st_=None
    for k in range(int(first)+1,80):
        t=t0+k*1000; q=d.execute('select x,y from member_sample where run_id=? and guid=? and t<=? order by t desc limit 1',(run,tk,t)).fetchone(); n=m=0
        for u,b,e in cc:
            if b<=t<e:
                z=d.execute('select x,y from creature_sample where run_id=? and instance_id=? and unit=? and t<=? order by t desc limit 1',(run,i,u,t)).fetchone()
                if z: n+=1; m+=math.dist(z,q)<=1000 if False else math.dist(z,q)/100<=11
        if n and m>=.8*n: st_=k; break
    R.append((c,first,st_)); print(c['set'],c['route'],c['inst'],f"yd {c['yd']:.0f} first new fights +{first:.0f} (model {c['walk']:.0f}) stand +{st_} (model {c['draw']:.0f})")
far=[(c,f,s_) for c,f,s_ in R if c['yd']>40 and c['own'] and s_]
print('stand/model median',st.median(s_/c['draw'] for c,f,s_ in far),'minus',st.median(s_-c['draw'] for c,f,s_ in far),'first/model minus',st.median(f-c['walk'] for c,f,s_ in far))
for add in (0,8,12,16,20):
    import copy; E=[];B=[]
    for c in cs:
        k=dict(c); 
        if c['yd']>40: k['draw']=c['draw']+add; k['walk']=c['walk']+4*(add>0)
        x=abs(sim2(k)-real(c)); E.append(x); B+= [x] if len(c['C'])>=7 else []
    print(add,'median',st.median(E),'big',st.median(B),'worst',max(E))
