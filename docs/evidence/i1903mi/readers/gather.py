"""gather.py: Ironfur stacks by seconds since the first hit of a fight that reaches five enemies: the logged Guardians, and the staged ones (from casts, 9 s each)."""
import sqlite3,json,bisect,sys,collections as C
B=[(0,3),(3,6),(6,10),(10,15),(15,20),(20,30),(30,45),(45,60)]
def fights(D):
    T=[d[0] for d in D];o=[]
    for t in T:
        if o and t-o[-1][1]<=6000: o[-1][1]=t
        else: o.append([t,t])
    r=[]
    for a,b in o:
        n=max((len({d[1] for d in D[bisect.bisect_left(T,x-3000):bisect.bisect_right(T,x+500)]}) for x in range(a,min(b,a+20000),1000)),default=0)
        if n>=5 and b-a>20000: r.append((a,b))
    return r
def show(lab,X): print('%-26s'%lab,' '.join('%d-%ds %.1f'%(a,b,sum(X[i])/len(X[i])) if X[i] else '-' for i,(a,b) in enumerate(B)))
def fill(X,F,st):
    for a,b in F:
        for i,(x,y) in enumerate(B):
            for t in range(a+x*1000,min(a+y*1000,b),500): X[i].append(st(t))
Z=C.defaultdict(list)
for g in('g20','g22','g23','g24','g25a'):
    r=sqlite3.connect(g+'.sqlite')
    D=[(t,(tg,json.loads(js).get('targetInstance'))) for t,tg,js in r.execute("select t,tgt,js from ev where side='source:DamageDone' and type='damage' order by t")]
    S=[(0,0)]
    for t,ty,js in r.execute("select t,type,js from ev where side='target:Buffs' and ab=192081 order by rowid"): S.append((t,{'applybuff':1,'removebuff':0}.get(ty,json.loads(js).get('stack',S[-1][1]))))
    K=[s[0] for s in S]; F=fights(D); X=C.defaultdict(list); f=lambda t:S[bisect.bisect_right(K,t)-1][1]
    fill(X,F,f); fill(Z,F,f); show(g+' (%d fights)'%len(F),X)
show('all five logs',Z)
