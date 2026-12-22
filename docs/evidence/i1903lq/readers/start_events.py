import sqlite3,json,sys,collections as C
c=sqlite3.connect(f"file:{sys.argv[1]}?mode=ro",uri=True,timeout=30); r=c.execute("select max(run_id) from event").fetchone()[0]
o=[t for t,p in c.execute("select t,payload from event where run_id=? and type='block_plan'",(r,))]
cols=[x[1] for x in c.execute("pragma table_info(event)")]; print(cols)
rows=c.execute("select t,guid,type,payload from event where run_id=? and type in ('taken','died','soak_stand_in','order','defensive','defensive_hit','cast') order by t",(r,)).fetchall()
t0=min(t for t,g,ty,p in rows if '1297797' in p or '1242887' in p) if rows else 0
for t,g,ty,p in rows:
    d=json.loads(p)
    if ty=='died' or ty=='soak_stand_in' or (ty=='taken' and d.get('spell') in (1297797,1242887)) or (ty in('cast',) and d.get('spell') in (55233,48792,1966,31224,498,108271,2645,118038,386208,5277,6940)) or ty=='defensive_hit':
        print(round((t-t0)/1000,1),g,ty,{k:v for k,v in d.items() if k in('spell','damage','absorbed','absorbs','hp_pct','wall','after_pct','driver_spell','projected_pct','lowest_pct','order_state','killer','what','own_standing','no_defensive')})
