import sqlite3,statistics as S,sys
o=sqlite3.connect('file:%s?mode=ro'%sys.argv[1],uri=True)
rows=o.execute("select d.guid,d.t,d.source,u.entry,d.armor,d.health_removed+d.absorbed from damage_taken d join unit u on u.id=d.source where coalesce(d.spell,0)=0 and d.armor>0 order by d.guid,d.t").fetchall()
def run(entry,dur,cool):
    by={}; last={}; stacks=[] ; end=0; n=0; g0=None; st=0
    for g,t,s,e,a,h in rows:
        if g!=g0: last={};end=0;st=0;g0=g
        if t>end: st=0
        by.setdefault(st,[]).append(a)
        if e==entry and h>0 and t-last.get(s,-9e9)>=cool: last[s]=t; st+=1; end=t+dur
    for k in sorted(by)[:9]: print(entry,'expected stacks',k,'n',len(by[k]),'median armor',S.median(by[k]))
run(241813,2000,4000); run(245190,5000,6000)
