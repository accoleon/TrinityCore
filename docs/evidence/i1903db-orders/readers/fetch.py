"""Each fetch of the pack beside the Spirit of Hunger 11000565: when the tank set out, waited, drew, turned back, how it judged the patrol then, and whether the Spirit joined.
usage: fetch.py ARCHIVE [UNTIL_S]"""
import sqlite3,sys,json,math
q=sqlite3.connect(f"file:{sys.argv[1]}?mode=ro",uri=True); until=float(sys.argv[2]) if len(sys.argv)>2 else 1e9
run=q.execute("select max(run_id) from member_sample").fetchone()[0]
for kid,i,s in q.execute("select id,instance_id,started_ms from keystone_run where run_id=? order by id",(run,)).fetchall():
    m=dict(q.execute("select guid,spec from keystone_member where keystone_run=?",(kid,))); T=[g for g,x in m.items() if x in(250,268,104)][0]
    j=[(b-s)/1000 for b, in q.execute("select begin_ms from creature_combat c join unit u on u.id=c.unit where c.run_id=? and c.instance_id=? and u.low=187 and u.name='Spirit of Hunger'",(run,i))]
    rows=[((t-s)/1000,ty,json.loads(p),x,y) for t,ty,p,x,y in q.execute("select t,type,payload,x,y from event_row where run_id=? and instance_id=? and guid=? and type in('chain','walk_plan','patrol_pass','patrol_party','patrol_backs','carry') and t>? order by t",(run,i,T,s))]
    begins=[r[0] for r in rows if r[1]=="walk_plan" and str(r[2].get("order","")).split("+")[0].split(",")[0] in("11000505","11000535","11000529","11000525","11000530")]
    print(f"key {kid}: Spirit joins {[round(v) for v in j]}; fetch planned {[round(b,1) for b in begins]}")
    if not begins: continue
    for t,ty,e,x,y in rows:
        if not begins[0]<=t<=begins[0]+45: continue
        if ty=="patrol_backs": print(f"   {t:6.1f} backs {e['walk']} draw ({e['draw_x']:.0f},{e['draw_y']:.0f}) ways {e['ways'].count('|')+1} {e['ways'][:300]}")
        elif ty=="patrol_pass": print(f"   {t:6.1f} pass {e['result']} {e['walk']} wait {e.get('wait_s')} waited {e['waited_ms']} {e.get('patrols')}")
        elif ty=="patrol_party": print(f"   {t:6.1f} party {e['result']} draw ({e['draw_x']:.0f},{e['draw_y']:.0f}) at ({e['x']:.0f},{e['y']:.0f}) {e['draw_yd']:.0f} yd")
        elif ty=="chain" and e["result"] in("begin","draw","pack_drawn","regroup","gathered","stand_short","follow_held","broken","joined"): print(f"   {t:6.1f} {e['result']} {e.get('name','')} from ({x:.0f},{y:.0f})",{k:(round(v,1) if isinstance(v,float) else v) for k,v in e.items() if k in("distance","not_joined","walk_yd","patrol_sec","patrol_clear_yd","patrol_spawn","tried","pack")})
