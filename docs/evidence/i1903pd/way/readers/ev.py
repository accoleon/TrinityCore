import sqlite3,sys,json
# ev.py set inst lo hi [types] : group events and combat edges
s,i,lo,hi=sys.argv[1],int(sys.argv[2]),float(sys.argv[3]),float(sys.argv[4])
c=sqlite3.connect(f'/tmp/pd/{s}/ev.sqlite')
t0=c.execute('select started_ms from keystone_run where instance_id=? order by id desc',(i,)).fetchone()[0]
rows=[]
for t,b,e,by,rs,n,hp,mh,bx,ex in c.execute('select begin_ms,begin_ms,end_ms,end_by,reason,u.name,begin_hp,max_hp,begin_x,end_x from creature_combat cc join unit u on u.id=cc.unit where instance_id=?',(i,)):
    rows.append(((b-t0)/1e3,'+ '+n+f' x{bx:.0f}'))
    if e: rows.append(((e-t0)/1e3,'- '+n+f' {by}/{rs}'))
skip=set(sys.argv[5].split(',')) if len(sys.argv)>5 else set()
names=dict(c.execute('select guid,name from bot'))
for t,g,f,ty,p in c.execute("select t,guid,feature,type,payload from event_row where instance_id=? and subsystem='Group' and feature in ('pull','lead','passage','hold','recovery','pace','gate','way','stuck','boon') and type not in ('stand_pack','leftover','engaged','kill') and t between ? and ? order by t",(i,t0+lo*1e3,t0+hi*1e3)):
    if ty in skip or f in skip: continue
    d=json.loads(p)
    for k in('group','instance_id','entry','key_level','spawn_id'): d.pop(k,None)
    if ty=='capacity' and d.get('result')=='incoming': continue
    d={k:(round(v,1) if isinstance(v,float) else v) for k,v in d.items()}
    rows.append(((t-t0)/1e3,f"{names.get(g,g)} {f}.{ty} "+' '.join(f'{k}={v}' for k,v in d.items())[:300]))
for t,r in sorted(rows):
    if lo<=t<=hi: print(f'{t:7.1f} {r}')
