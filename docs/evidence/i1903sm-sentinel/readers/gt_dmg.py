"""gt_dmg.py DB: Glacial Torment per route: ticks a minute, damage a minute and a tick, applications a cast and their ticks, the +20 logs beside ours"""
import sqlite3,sys,collections as C
from lg import load,RUNS
from gt_log import fight
from dl import fights
T=C.defaultdict(lambda:[0,0,0.,0])
for r in (24460440,23320902,23351536,26968381):
    o=load(r); a,e=fight(o); ev=o['ev']
    D=[x for x in ev['DamageTakenFriendlies'] if x['abilityGameID']==1235549 and a<=x['s']<=e and x['type']=='damage']
    ap=[x for x in ev['DebuffsFriendlies'] if x['abilityGameID']==1235549 and x['type']=='applydebuff' and a<=x['s']<=e]
    n=[x for x in ev['CastsEnemies'] if x['abilityGameID']==1235549 and x['type']=='cast' and a<=x['s']<=e]
    m=(e-a)/60; k=sum(x.get('amount',0)+x.get('absorbed',0) for x in D)
    print('log',r,'+%d'%RUNS[r],'ticks a minute %.1f'%(len(D)/m),'damage a minute %.2fM'%(k/m/1e6),'a tick %.0fk'%(k/max(1,len(D))/1e3),'applications',len(ap))
d=sqlite3.connect(f'file:{sys.argv[1]}?mode=ro',uri=True); R=d.execute('select max(run_id) from encounter').fetchone()[0]
for eid,run,inst,a,e,res,ks in fights(d,3208):
    if run!=R: continue
    n,k=d.execute('select count(*),sum(health_removed+absorbed) from damage_taken where run_id=? and instance_id=? and spell=1235549 and t between ? and ?',(run,inst,a,e)).fetchone()
    q=T[ks[2],ks[1]]; q[0]+=n; q[1]+=k; q[2]+=(e-a)/60000; q[3]+=1
for (ro,l),(n,k,m,f) in T.items(): print('ours',ro,'+%d'%l,f,'fights','ticks a minute %.1f'%(n/m),'damage a minute %.2fM'%(k/m/1e6),'a tick %.0fk'%(k/n/1e3))
