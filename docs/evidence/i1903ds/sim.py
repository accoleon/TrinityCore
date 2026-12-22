"""Replays the Feral cooldown rules over the seconds each druid struck an enemy (i1903df archive) and scores the overlap.
Each druid's timeline: a second is open when it dealt direct damage; its weight is the number of enemies struck in the 3 s around it.
Value of a second = weight x (1.15 with Tiger's Fury) x (1.20 with Incarnation) x (1.12 with the trinket) x (1.10 with the potion): the
factors rank the rules, they are not a damage model."""
import sqlite3,json,sys
from collections import defaultdict
c=sqlite3.connect(sys.argv[1]); run=int(sys.argv[2])
DUR=dict(tf=float(sys.argv[3]),inc=float(sys.argv[4]),tr=20,pot=30); CD=dict(tf=30,inc=float(sys.argv[5]),tr=float(sys.argv[6]),pot=300)
F=dict(tf=1.15,inc=1.20,tr=1.12,pot=1.10)
def rules_old(up,cd): 
    return dict(tf=lambda:1,inc=lambda:1,tr=lambda:1,pot=lambda:1)
def mk(hold,incwait,trwin,potinc):
    def f(up,cd):
        return dict(tf=lambda:not(1<cd('inc')<=hold),
                    inc=lambda:up('tf') or cd('tf')>incwait,
                    tr=lambda:up('inc') or (trwin is not None and cd('inc')>trwin),
                    pot=lambda:up('inc') if potinc else 1)
    return f
R={'SimC, potion free':mk(10,1e9,30,False),'SimC, potion free, trinket current':mk(10,1e9,-1,False),'trinket in Inc only':mk(0,0,30,False),'current':rules_old,'SimC (Inc only in TF, hold 10)':mk(10,1e9,30,True),'hold 10, Inc waits TF<=10':mk(10,10,30,True),'hold 15, Inc waits<=10':mk(15,10,30,True),'hold 20, waits<=10':mk(20,10,30,True),
 'no hold, Inc waits<=10':mk(0,10,30,True),'no hold, no wait, trinket+potion in Inc':mk(0,0,30,True),'same, trinket free >60':mk(0,0,60,True),'hold 10 waits<=5':mk(10,5,30,True),'hold 10 waits<=5 potion free':mk(10,5,30,False)}
def weights():
    out=[]
    for (n,) in c.execute("select distinct name from e where run_id=? and name like 'Tuf%'",(run,)).fetchall():
        tg=defaultdict(set)
        for t,p in c.execute("select t,payload from e where run_id=? and name=? and type='done' and feature='damage'",(run,n)):
            p=json.loads(p)
            if p.get('kind')!='periodic': tg[t//1000].add(p['target_guid'])
        if not tg: continue
        lo,hi=min(tg),max(tg)
        out.append((n,[len(set().union(*(tg.get(s+d,set()) for d in(-1,0,1)))) for s in range(lo,hi+1)]))
    return out
W=weights()
for name,rf in R.items():
    tot=base=0; al=n=0; uses=defaultdict(int)
    for _,w in W:
        last={}; 
        for s,x in enumerate(w):
            up=lambda k:k in last and s-last[k]<DUR[k]
            cd=lambda k:max(0,CD[k]-(s-last[k])) if k in last else 0
            r=rf(up,cd)
            if x:
                for k in('tf','inc','tr','pot'):
                    if cd(k)==0 and r[k](): last[k]=s; uses[k]+=1; 
                    if k=='inc' and last.get('inc')==s: n+=1; al+=up('tf')
            v=x
            for k in F:
                if up(k): v*=F[k]
            tot+=v; base+=x
    print(f"{name:42} value {tot/base:.4f}  uses {dict(uses)}  Incarnations in Tiger's Fury {al}/{n}")
