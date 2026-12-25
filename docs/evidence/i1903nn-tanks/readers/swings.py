import sqlite3
db=sqlite3.connect('/tmp/nn/w/live.sqlite'); H=db.execute("select t,amount,flags&2 from damage_done where guid=176 and spell=33917 order by t").fetchall(); g=[]
for t,a,c in H:
    a=a/2 if c else a
    if g and t-g[-1][0]<60: g[-1][1].append(a)
    else: g.append((t,[a]))
v=[max(x[1])/1e3 for x in g]; b=sorted(v)[len(v)//4]; r=[x/b>1.55 for x in v]; print('swings',len(v),'thousands, criticals halved',[round(x) for x in v]); print('raised',sum(r),'two raised in a row',sum(x and y for x,y in zip(r,r[1:])))
