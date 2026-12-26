import sqlite3,collections as C,statistics as S,math,bisect,sys
from log import q
J='/home/accoleon/.claude-personal/jobs/dfafac33/tmp/'
INST=set(range(1,9)) if 'qe.sqlite' in ' '.join(sys.argv) else set()
def one(a):
    path,full,cut=a
    A=C.defaultdict(list); d=sqlite3.connect(f'file:{path}?mode=ro',uri=True); d.text_factory=lambda b:b.decode('utf8','replace'); rn=d.execute('select max(run_id) from keystone_run').fetchone()[0]
    K=[z for z in d.execute('select id,instance_id,started_ms from keystone_run where run_id=?',(rn,)).fetchall() if full or not INST or z[1] in INST]
    ends=dict(d.execute('select instance_id,max(t) from damage_taken where run_id=? group by 1',(rn,)))
    ent=dict(d.execute('select id,entry from unit'))
    aur=C.defaultdict(list); ms=C.defaultdict(list)
    for t,g,i,w,c in d.execute('select t,guid,instance_id,what,caster from member_aura where run_id=? and spell=1297701',(rn,)): aur[i].append((t,g,w,c))
    dt=C.defaultdict(list)
    for t,g,i,s,sp,h,a,x,y,hp,mh in d.execute('select t,guid,instance_id,source,spell,health_removed,absorbed,x,y,hp,max_hp from damage_taken where run_id=? and spell in (1297699,1297701)',(rn,)): dt[i].append((t,g,s,sp,x,y,hp,mh))
    for t,g,i,x,y in d.execute('select t,guid,instance_id,x,y from member_sample where run_id=?',(rn,)): ms[i,g].append((t,x,y))
    for v in ms.values(): v.sort()
    cc=C.defaultdict(list)
    for i,u,b,e in d.execute('select instance_id,unit,begin_ms,end_ms from creature_combat where run_id=? and end_ms is not null',(rn,)):
        if ent.get(u)==241813: cc[i].append((u,b,e))
    n=0
    for k,i,st in K:
        if i not in ends or (full and ends[i]-st<1400000): continue
        n+=1; hi=st+(cut or 1e9)*1000
        role=dict(d.execute('select guid,role from keystone_member where keystone_run=?',(k,)))
        sup=[z for z in dt[i] if z[3]==1297699 and st<=z[0]<=hi]; tick=[z for z in dt[i] if z[3]==1297701 and st<=z[0]<=hi]
        au=[z for z in aur[i] if st<=z[0]<=hi]; A['what codes']+= [z[2] for z in au]
        ap=[z for z in au if z[2]==1]; rm=sorted(z for z in au if z[2]!=1)
        life=[(e-b)/1e3 for u,b,e in cc[i] if b<hi]
        A['throw hits per key'].append(len(sup)); A['ticks per key'].append(len(tick)); A['applied per key'].append(len(ap)); A['life']+=life; A['gatherer fights'].append(len(life)); A['gatherer-seconds'].append(sum(life))
        for a in ap:
            r=[z[0] for z in rm if z[1]==a[1] and z[0]>=a[0]]; dur=(min(r)-a[0])/1e3 if r else 20; A['stay s'].append(dur); A['role '+role.get(a[1],'?')].append(1)
            A['own pool at opening'].append(any(s[1]==a[1] and 800<=a[0]-s[0]<=1300 for s in sup))
        P=lambda g,t:(lambda L:(lambda k:min(L[max(0,k-1):k+1],key=lambda z:abs(z[0]-t),default=None))(bisect.bisect(L,(t,))))(ms[i,g])
        for s in sup:
            p=P(s[1],s[0]); z=P(s[1],s[0]+1000); z2=P(s[1],s[0]+2000)
            A['victim role '+role.get(s[1],'?')].append(1)
            if p and z and abs(z[0]-s[0]-1000)<600: A['moved in 1 s after hit'].append(math.hypot(z[1]-p[1],z[2]-p[2]))
            if p and z2 and abs(z2[0]-s[0]-2000)<600: A['moved in 2 s after hit'].append(math.hypot(z2[1]-p[1],z2[2]-p[2]))
            m=[P(g,s[0]+1000) for g in role]; A['members in pool at opening'].append(sum(1 for w in m if w and p and math.hypot(w[1]-p[1],w[2]-p[2])<=4))
        for t in tick: A['health pct at tick'].append(100*t[6]/t[7] if t[7] else 0)
    return path,n,A
def rep(R):
    T=C.defaultdict(list); n=0
    for p,m,A in R:
        n+=m
        for k,v in A.items(): T[k]+=v
    print('keys',n); print('what',C.Counter(T.pop('what codes',[])))
    for k,v in T.items(): print(k,q(v),'sum %.0f mean %.2f'%(sum(v),sum(v)/max(1,len(v))))
if __name__=='__main__':
    from multiprocessing import Pool
    a=[(J+p+'.sqlite',True,None) for p in ('pb','pg','pd','pn')] if len(sys.argv)<2 else [(sys.argv[1],False,float(sys.argv[2]))]
    with Pool(4) as P_: rep(P_.map(one,a))
