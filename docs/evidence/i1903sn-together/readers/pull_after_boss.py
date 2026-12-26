import sys; sys.path.insert(0,sys.argv[0].rsplit('/',1)[0]); from lib import *
# for each 24460440 key: the pull at 560-760 s, creatures, first and last begin, kills, casts of dealers
for path,ids in ((sys.argv[1],None),(sys.argv[2],None)):
    db=op(path); R,K=keys(db); print(path)
    for kid,inst,st,route,lvl,M in K:
        if '24460440' not in route: continue
        rows=[((x-st)/1000,(y-st)/1000 if y else None,by,sx,sy) for x,y,by,sx,sy in db.execute("select c.begin_ms,c.end_ms,c.end_by,c.begin_x,c.begin_y from creature_combat c join unit u on u.id=c.unit where c.run_id=? and c.instance_id=? and c.begin_ms>=? and u.name not in ('Past Self','Snake')",(R,inst,st+540000))]
        rows=[r for r in rows if r[4]<-5400 and r[0]<760]
        if not rows: print(kid,'none'); continue
        a=min(r[0] for r in rows); print(kid,f'begins {a:.0f}, {len(rows)} creatures, last joins {max(r[0] for r in rows):.0f};','killed at',sorted(round(r[1]-a) for r in rows if r[2]=='killed' and r[1]),'others',C.Counter(r[2] for r in rows if r[2]!='killed'))
