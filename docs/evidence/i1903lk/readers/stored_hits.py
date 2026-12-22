# every Pulverize hit in the stored archive: last tomb tick, escape rows, distinct steer targets, positions
"""Run beside kl.sqlite (the i1903kl archive, unpacked)."""
import sqlite3,json,collections as C
c=sqlite3.connect('file:kl.sqlite?mode=ro',uri=True); K=C.Counter()
for R,nm in ((4,'base'),(5,'1'),(6,'2')):
    n=json.load(open(f'../../i1903kl/names-{nm}.json'))
    for t,g,x,y in c.execute("select t,guid,x,y from event where run_id=? and feature='damage' and type='taken' and json_extract(payload,'$.spell')=1240280",(R,)).fetchall():
        ev=c.execute("select t,feature,type,x,y,payload from event where guid=? and t between ? and ? and (feature in('avoid','owner') or type='leg' or (type='taken' and json_extract(payload,'$.spell')=1241464)) order by t,id",(g,t-6000,t)).fetchall()
        tick=[e[0] for e in ev if e[2]=='taken']; legs=[(e[0],json.loads(e[5])) for e in ev if e[2]=='leg']; av=[(e[0],json.loads(e[5])) for e in ev if e[1]=='avoid']; ow=[(e[0],json.loads(e[5])) for e in ev if e[1]=='owner']
        mv=next((e[0] for e in ev if e[3] and abs(e[3]-ev[0][3])+abs(e[4]-ev[0][4])>.5),None) if ev else None
        zs={(round(l['dst_x'],1),round(l['dst_y'],1),round(l['dst_z'])) for _,l in legs}
        print(nm,n.get(str(g)),'last tick',round((tick[-1]-t)/1000,1) if tick else None,'first move',round((mv-t)/1000,1) if mv else None,'legs',len(legs),C.Counter(l['caller'] for _,l in legs).most_common(3),'targets',len({z[:2] for z in zs}),'floors',sorted({z[2] for z in zs}),'| avoid',[(round((a-t)/1000,1),p.get('what'),p.get('chosen',''),p.get('why','')) for a,p in av][-4:],'owner',[(round((a-t)/1000,1),p.get('owner'),p.get('caller')) for a,p in ow][-2:])
