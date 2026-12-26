"""split.py DB [ROUTE]: the second gather key by key, seconds from the key's start: first blow (the Keen-Eyed Strikers 11000545.. enter), each group's entry, the last entry, the last kill of the
gather, the next pull's first entry, damage a second of the party from the first entry to the last kill, the largest number of creatures alive, the patrol's entry and the deaths."""
import sqlite3,sys,statistics
c=sqlite3.connect(f'file:{sys.argv[1]}?mode=ro',uri=True); route=sys.argv[2] if len(sys.argv)>2 else 'log-23351536'
rows=[]
for k,run,inst,st in c.execute("select id,run_id,instance_id,started_ms from keystone_run where route=?",(route,)).fetchall():
    name=c.execute('select name from keystone_member where keystone_run=? limit 1',(k,)).fetchone()[0][-2:]
    gs=','.join(str(g) for g, in c.execute('select guid from keystone_member where keystone_run=?',(k,)))
    F=[((b-st)/1000,(e-st)/1000 if e else None,by,en,x,y,u) for b,e,by,en,x,y,u in c.execute("select begin_ms,end_ms,end_by,entry,begin_x,begin_y,cc.unit from creature_combat cc join unit u on u.id=cc.unit where cc.run_id=? and cc.instance_id=? and max_hp>4000000 order by begin_ms",(run,inst))]
    G=[f for f in F if f[4]<4235 and f[5]>-5165 and f[5]<-5060 and f[0]<330]
    if not G: print(name,'none'); continue
    s0=G[0][0]; pat=[f for f in G if f[3]==245855 and f[4]>4140]
    fight=[f for f in G if f not in pat]; last=max(f[1] or 420 for f in fight); lastin=max(f[0] for f in fight)
    nx=min((f[0] for f in F if f[0]>lastin and f not in G),default=None)
    ent={}
    for f in fight: ent.setdefault(round(f[0]),0); ent[round(f[0])]+=1
    dmg=c.execute(f"select sum(amount) from damage_done where run_id=? and guid in ({gs}) and t between ? and ?",(run,st+s0*1000,st+last*1000)).fetchone()[0] or 0
    hp=c.execute("select 1").fetchone()
    dead=[]
    for g,n in c.execute('select guid,role from keystone_member where keystone_run=?',(k,)):
        z=c.execute("select t from damage_taken where run_id=? and guid=? and killed=1 and t between ? and ?",(run,g,st,st+420000)).fetchall(); dead+=[(round((t-st)/1000),n) for t, in z]
    prev=max((f[1] for f in F if f[1] and f[0]<s0-5),default=0)
    rows.append((name,prev,s0,lastin,last,nx or 420,dmg/(last-s0)/1e6,dmg/1e6))
    print(f"{name} prev kill {prev:.0f} first in {s0:.0f} last in {lastin:.0f} last kill {last:.0f} next in {nx and round(nx)} | walk {s0-prev:.0f} draw {lastin-s0:.0f} fight {last-lastin:.0f} after {(nx or 420)-last:.0f} | first in to next {(nx or 420)-s0:.0f} | {dmg/(last-s0)/1e6:.2f}M/s total {dmg/1e6:.0f}M n {len(fight)} entries {ent} | patrol {[(round(f[0]),f[1] and round(f[1]),f[2]) for f in pat]} deaths {sorted(dead)}")
for i,l in enumerate(('prev','first in','last in','last kill','next','M/s','M')): print(l,round(statistics.median(r[i+1] for r in rows),2),end=' | ')
for l,a,b in (('walk',1,2),('draw',2,3),('fight',3,4),('after',4,5),('in to next',2,5)): print(l,round(statistics.median(r[b]-r[a] for r in rows),1),end=' | ')
print()
