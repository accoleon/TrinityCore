# dummies: plain hit inside Colossus Smash over outside, at equal Avatar state; Overpower's critical over plain ratio
import sqlite3,json,sys,statistics as S,collections as C
db=sqlite3.connect(f'file:{sys.argv[1]}?mode=ro',uri=True)
for run in map(int,sys.argv[2].split(',')):
    c=[(t/1000,json.loads(p)) for t,p in db.execute("select t,payload from event where run_id=? and guid=95 and type='cast_verified'",(run,))]
    f=lambda sp:[t-d.get('read_ms',300)/1000 for t,d in c if d['spell']==sp]
    cs,av=f(167105),f(107574); R=C.defaultdict(list);O=[[],[]]
    for t,p in db.execute("select t/1000.0,payload from event where run_id=? and guid=95 and feature='damage' and type='done'",(run,)):
        d=json.loads(p)
        if d['spell']==7384: O[d['crit']].append(d['amount'])
        if d['crit'] or d['spell'] not in(388539,262115,1464,446005,50622): continue
        if any(.0<t-x<.6 or 9.6<t-x<13.2 for x in cs): continue
        R[(d['spell'],any(0<t-x<9.6 for x in cs),any(0<t-x<20 for x in av))].append(d['amount'])
    o=[]
    for sp in(388539,262115,446005,50622):
        for a in(False,True):
            x,y=R[(sp,True,a)],R[(sp,False,a)]
            if len(x)>8 and len(y)>8:o.append(f'{sp} avatar {a}: {S.mean(x)/S.mean(y):.2f} ({len(x)}/{len(y)})')
    print(run,'Colossus Smash over none:',o,'Overpower crit/plain %.2f (%d/%d)'%(S.mean(O[1])/S.mean(O[0]),len(O[1]),len(O[0])) if O[0] and O[1] else '')
