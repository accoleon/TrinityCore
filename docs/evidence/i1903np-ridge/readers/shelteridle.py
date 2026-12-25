# idle seconds of the stretch by the wind's phase: seconds with nothing fighting in which the shelter board holds the party. usage: shelteridle.py DB RUN
import sys,sqlite3,json,collections as C
d=sqlite3.connect(f"file:{sys.argv[1]}?mode=ro",uri=True); run=int(sys.argv[2])
for (f,t,n) in d.execute("select feature,type,count(*) from event_row where run_id=? and (feature='shelter' or type like '%shelter%' or feature='pull' and type='hold' or feature='group' and type='hold') group by 1,2",(run,)): print(f,t,n)
for r in d.execute("select json_extract(payload,'$.why'),json_extract(payload,'$.reason'),count(*) from event_row where run_id=? and feature='pull' and type like '%hold%' group by 1,2 order by 3 desc limit 25",(run,)): print(r)
