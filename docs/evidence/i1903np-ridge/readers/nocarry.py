# carries of Cryo Surge over 1.2 s without a place decision: tomb of the carrier, shelter, place refusals, movement. usage: nocarry.py DB RUN
import sys,sqlite3,json,collections as C
d=sqlite3.connect(f"file:{sys.argv[1]}?mode=ro",uri=True); run=int(sys.argv[2])
for i,g,t,a in d.execute("select instance_id,guid,t,json_extract(payload,'$.age_ms') from event_row where run_id=? and feature='dispel' and type='ended' and payload like '%1239860%'",(run,)).fetchall():
    if a<1200: continue
    b=t-a
    q="from event_row where run_id=? and instance_id=? and guid=? and t between ? and ? "
    if d.execute("select count(*) "+q+"and type='hazard' and payload like '%carried%'",(run,i,g,b-200,t+200)).fetchone()[0]: continue
    st=d.execute("select started_ms from keystone_run where run_id=? and instance_id=?",(run,i)).fetchone()[0]
    ev=C.Counter(f"{f}/{y}/{w or k or ''}" for f,y,w,k in d.execute("select feature,type,json_extract(payload,'$.what'),json_extract(payload,'$.kind') "+q,(run,i,g,b,t)))
    pos=d.execute("select t,x,y from member_sample where run_id=? and instance_id=? and guid=? and t between ? and ? order by t",(run,i,g,b-500,t+500)).fetchall()
    mv=max((((x-pos[0][1])**2+(y-pos[0][2])**2)**.5/100 for _,x,y in pos),default=-1)
    held=d.execute("select count(*) from damage_taken where run_id=? and instance_id=? and guid=? and spell in(1241464) and t between ? and ?",(run,i,g,b-1500,t)).fetchone()[0]
    print(i,g,f"{(b-st)/1000:.0f}s age {a} moved {mv:.1f} yd tomb ticks {held}",{k:v for k,v in ev.items() if any(s in k for s in('shelter','place','avoid','stand','hazard','jail','refus'))})
