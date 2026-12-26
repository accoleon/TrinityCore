"""slam.py ARCHIVE...: Bonespike Slam 1235129: which roles it struck, seconds after the last Hearty Bellow, distance to the tank and the boss, health lost"""
import sqlite3,sys,json,math,collections
for d in sys.argv[1:]:
    c=sqlite3.connect('file:%s?mode=ro'%d,uri=True); run=c.execute('select max(run_id) from keystone_run').fetchone()[0]
    m={g:(k,n) for k,g,n in c.execute('select keystone_run,guid,name from keystone_member')}
    bel=collections.defaultdict(list)
    for t,g in c.execute("select t,guid from event_row where feature='knockback' and type='started' and payload like '%\"spell\":1235125,%'"):
        if g in m: bel[m[g][0]].append(t)
    ev=collections.defaultdict(list)
    cols=[r[1] for r in c.execute('pragma table_info(damage_taken)')]
    for t,g,a,x,y in c.execute('select t,guid,health_removed,x,y from damage_taken where spell=1235129 order by t'):
        if g in m: ev[(m[g][0],t//1500)].append((t,g,a))
    n=collections.Counter(); H=[]
    for (k,_),v in ev.items():
        for t,g,a in v:
            r=m[g][1][:6]; n[r]+=1
            if r!='Morvik': H.append((m[g][1],round(min((t-b for b in bel[k] if b<=t),default=-1)/1000,1),a))
    print(d,'slams',len(ev),dict(n),H[:40])
