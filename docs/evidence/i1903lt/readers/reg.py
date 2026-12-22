import sqlite3,json,bisect,collections as C,numpy as np,sys
r=sqlite3.connect('/tmp/lt-ref.sqlite'); N=sqlite3.connect('/tmp/lt-dbc.sqlite')
nm=lambda i:(N.execute('select Name from SpellName where ID=?',(i,)).fetchone() or ['?'])[0]
def run(sp,ab,pet=0,tg=None):
    A=[]
    for t,j in r.execute("select t,js from ev where spec=? and kind='cast' and pet=0 order by t",(sp,)):
        e=json.loads(j)
        if e.get('resourceActor')==1 and e.get('attackPower'): A.append((t,e['attackPower'],e.get('versatility') or 0))
    T=[a[0] for a in A]; Y=[];B=[];W=[]
    seen=set(); cnt=C.Counter(x[0] for x in r.execute("select t from ev where ab=? and spec=? and kind='damage' and (pet>0)=?",(ab,sp,pet)))
    for t,u,h,j in r.execute("select t,unmit,hit,js from ev where ab=? and spec=? and kind='damage' and (pet>0)=? and unmit>0",(ab,sp,pet)):
        i=bisect.bisect(T,t+.05)-1
        if i<0 or t-T[i]>1.5: continue
        if t in seen: continue
        seen.add(t)
        Y.append(np.log(u/A[i][1]/(1+A[i][2]/10800))); b=set(int(x) for x in json.loads(j).get('buffs','').strip('.').split('.') if x); b|={'n%d'%(cnt[t]>5)}; B.append(b); W.append(t)
    allb=C.Counter(x for b in B for x in b); n=len(Y); names=[x for x,k in allb.items() if .06*n<k<.94*n and k>=8]
    Y=np.array(Y); act=[]; X=np.ones((n,1))
    for _ in range(9):
        be=np.linalg.lstsq(X,Y,rcond=None)[0]; res=Y-X@be; best=None
        for x in names:
            if x in act: continue
            v=np.array([x in b for b in B],float); X2=np.c_[X,v]; q=np.linalg.lstsq(X2,Y,rcond=None)[0]; s=((Y-X2@q)**2).sum()
            if best is None or s<best[0]: best=(s,x,v)
        if not best or best[0]>.93*(res**2).sum(): break
        act.append(best[1]); X=np.c_[X,best[2]]
    be=np.linalg.lstsq(X,Y,rcond=None)[0]; print(sp,ab,nm(ab),'n',n,'base unmit/AP/vers %.3f'%np.exp(be[0]),'resid sd %.3f'%(Y-X@be).std(),[(a,nm(a) if isinstance(a,int) else '',round(float(np.exp(b)),2),allb[a]) for a,b in zip(act,be[1:])])
for a in (50842,206930,433895,460501,55078,52212,434144,49998): run('DeathKnight-Blood',a)
run('DeathKnight-Blood',434574,1); run('DeathKnight-Blood',1)
for a in (415091,432616,81297,275773,1241413,414448,1239282,1): run('Paladin-Holy',a)
run('Paladin-Holy',447258,1)
