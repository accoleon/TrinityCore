import sqlite3,json,sys
F,guid,enc=sys.argv[1],int(sys.argv[2]),int(sys.argv[3])
db=sqlite3.connect(f"file:{F}?mode=ro",uri=True)
o,e=db.execute("select opened_ms,ended_ms from encounter where id=?",(enc,)).fetchone()
casts=[t for (t,) in db.execute("select t from event where guid=? and type='cast_verified' and json_extract(payload,'$.spell')=473728 and t between ? and ? order by t",(guid,o,e))]
ticks=db.execute("select t,json_extract(payload,'$.spell'),json_extract(payload,'$.target') from event where guid=? and type='done' and feature='damage' and json_extract(payload,'$.spell') in (1214595,1213649) and t between ? and ? order by t",(guid,o,e)).fetchall()
for i,c in enumerate(casts):
    nxt=casts[i+1] if i+1<len(casts) else e
    tk=[x for x in ticks if c-200<=x[0]<min(nxt,c+4000)]
    ids=set(x[1] for x in tk); tg=set(x[2] for x in tk)
    span=(tk[-1][0]-tk[0][0])/1000 if tk else 0
    print(f"{(c-o)/1000:6.1f} ticks={len(tk):3d} span={span:.2f}s spell={ids} targets={len(tg)}")
