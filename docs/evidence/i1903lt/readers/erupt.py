import sqlite3,math
r=sqlite3.connect('/tmp/lt-ref.sqlite')
S={50842:32,433895:32,55078:32,52212:32,434144:32,1310571:32}
W="spec='DeathKnight-Blood' and kind='damage'"
V=[]
for t,a,u in r.execute(f"select t,amount,unmit from ev where {W} and ab=434246 order by t"):
    if V and t-V[-1][0]<.2: V[-1][1].append((a,u))
    else: V.append([t,[(a,u)]])
names=dict(r.execute("select distinct ab,name from ev where spec like 'Death%'"))
print([(a,n) for a,n in names.items()][:0])
for t,L in V:
    q=lambda c: r.execute(f"select total(amount+absorbed) from ev where {W} and t between ? and ? and {c}",(t-10.6,t-.02)).fetchone()[0]
    beast=q("pet=217228 "); own=q("pet=0 and ab in (50842,433895,55078,52212,434144,1310571)"); drw=q("pet>0 and pet!=217228 and ab in (50842,433895,55078,52212)")
    n=len(L); e=sum(a for a,_ in L)/n; cap=math.sqrt(8/n) if n>8 else 1
    print(round(t),'n',n,'per target %.0fk uncapped %.0fk'%(e/1e3,e/cap/1e3),'| beast %.0fk own shadow %.0fk weapons %.0fk'%(beast/1e3,own/1e3,drw/1e3),'ratio to .15*(beast+.1*own): %.2f'%(e/cap/(.15*(beast+.1*own))),'with weapons %.2f'%(e/cap/(.15*(beast+.1*(own+drw)))))
print(r.execute("select pet,count(*),group_concat(distinct name) from ev where spec like 'Death%' and pet>0 group by pet").fetchall())
