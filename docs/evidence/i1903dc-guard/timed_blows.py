# dc_blow.py <db>: every strike of a timed blow (Bellows 1234681/1235125, Feast of Misery 1238687, Pulverize 1240280) on a member:
# health it found against what it took; a member under it, the one it killed, and whether it stood at full health.
import sqlite3,sys,collections
db=sqlite3.connect('file:%s?mode=ro'%sys.argv[1],uri=True); R=db.execute("select max(run_id) from keystone_run").fetchone()[0]
N={1234681:'Ravenous Bellow',1235125:'Hearty Bellow',1238687:'Feast of Misery',1240280:'Pulverize'}
mem={g:(k,s) for k,g,s in db.execute("select m.keystone_run,m.guid,m.spec from keystone_member m join keystone_run k on k.id=m.keystone_run where k.run_id=?",(R,))}
last={}; C=collections.defaultdict(collections.Counter); bad=[]
for t,g,s,h,a,hp,mx,k in db.execute("select t,guid,spell,health_removed,absorbed,hp,max_hp,killed from damage_taken where run_id=? and spell in(1234681,1235125,1238687,1240280) order by t",(R,)):
    if g not in mem: continue
    new=t-last.get((g,s),0)>15000; last[(g,s)]=t
    if not new: continue        # the ticks that follow a strike
    found=100*(hp+h)/mx if not k else 100*h/mx
    c=C[s]; c['strikes']+=1
    if found>=99: c['at full']+=1
    if k: c['killed']+=1; bad.append((mem[g][0],mem[g][1],N[s],'found %.0f%% took %.0f%%'%(found,100*(h+a)/mx)))
for s,c in C.items(): print(N[s],dict(c),'under it %.1f%%'%(100*c['killed']/c['strikes']))
for b in bad: print('  key',*b)
