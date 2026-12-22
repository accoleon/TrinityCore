import sqlite3,json,bisect,collections as C,numpy as np
r=sqlite3.connect('/tmp/lt-ref.sqlite')
def fit(sp,ab,co,spw=False,extra=()):
    A=[]
    for t,j in r.execute("select t,js from ev where spec=? and kind='cast' and pet=0 order by t",(sp,)):
        e=json.loads(j)
        if e.get('resourceActor')==1 and e.get('attackPower'): A.append((t,e['spellPower'] if spw else e['attackPower'],e.get('versatility') or 0))
    T=[a[0] for a in A]; Y=[];F=[]
    for t,u,j in r.execute("select t,unmit,js from ev where ab=? and spec=? and kind='damage' and pet=0 and unmit>0",(ab,sp)):
        i=bisect.bisect(T,t+.05)-1
        if i<0 or i+1>=len(T) or t-T[i]>1 or A[i][1:]!=A[i+1][1:]: continue   # stats equal on both sides of the hit
        b=json.loads(j)['buffs'].split('.')
        if '31884' in b or '1271545' in b or any(x in b for x in extra): continue
        Y.append(u/A[i][1]/co); F.append(A[i][2])
    Y=np.array(Y);F=np.array(F,float); by=C.defaultdict(list)
    for y,f in zip(Y,F): by[int(f)].append(y)
    print(sp,ab,'n',len(Y),{k:(len(v),round(float(np.median(v)),3)) for k,v in sorted(by.items()) if len(v)>=8})
    med=[(k,np.median(v),len(v)) for k,v in by.items() if len(v)>=8]
    if len(med)>2:
        X=np.array([[1,k] for k,_,_ in med],float); y=np.array([m for _,m,_ in med]); w=np.sqrt([n for *_,n in med]); a,b=np.linalg.lstsq(X*w[:,None],y*w,rcond=None)[0]
        print('   level at field 0: %.3f, slope per rating %.6f -> multiplier %.3f, field offset %.0f'%(a,b,b*5400,5400-a/b if b else 0))
fit('Paladin-Holy',81297,.05*1.21); fit('Paladin-Holy',415091,1.98,extra=('223819',)); fit('Paladin-Holy',1239282,1.2,True); fit('Paladin-Holy',414448,2.56,True); fit('Paladin-Holy',1,1)
