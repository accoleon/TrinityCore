"""rage.py: Rage gained by source a minute and an event (without waste) outside and inside Incarnation, five or more enemies."""
import sqlite3,json,bisect,collections as C,statistics as st
d=sqlite3.connect('db2.sqlite');nm=lambda i:(d.execute("select Name from SpellName where ID=?",(i,)).fetchone() or ['?'])[0]
A=C.defaultdict(list);M=C.Counter();amts=C.defaultdict(C.Counter)
for g in('g20','g22','g23','g24','g25a'):
    r=sqlite3.connect(g+'.sqlite')
    D=[(t,(tg,json.loads(js).get('targetInstance'))) for t,tg,js in r.execute("select t,tgt,js from ev where side='source:DamageDone' and type='damage' order by t")];T=[x[0] for x in D]
    en=lambda t:len({x[1] for x in D[bisect.bisect_left(T,t-3000):bisect.bisect_right(T,t+500)]})
    inc=[];on=None
    for t,ty in r.execute("select t,type from ev where side='target:Buffs' and ab=102558 order by rowid"):
        if ty=='applybuff': on=t
        elif ty=='removebuff': inc.append((on or 0,t))
    I=lambda t:any(a<=t<=b for a,b in inc); k=lambda t:(I(t),'5+' if en(t)>=5 else '1-4')
    for t in range(T[0],T[-1],500):
        if en(t): M[k(t)]+=500/60000
    for t,ab,js in r.execute("select t,ab,js from ev where side='source:Resources' and type='resourcechange'"):
        j=json.loads(js)
        if j['resourceChangeType']==1 and en(t): A[k(t),ab].append((j['resourceChange'],j.get('waste',0))); amts[ab][j['resourceChange']]+=1
for w in((False,'5+'),(False,'1-4'),(True,'5+')):
    R=[(sum(x[0]-x[1] for x in v)/M[w],len(v)/M[w],ab,sum(x[1] for x in v)/M[w]) for (kk,ab),v in A.items() if kk==w]
    print(w,'min %.1f'%M[w],'total %.0f'%sum(x[0] for x in R)); print('   ',' | '.join('%s %d: %.0f a min, %.1f events'%(nm(a),a,x,n) for x,n,a,_ in sorted(R,reverse=True)[:14]))
print({a:c.most_common(5) for a,c in amts.items() if sum(c.values())>60})
