import sqlite3,json,sys
p,i,a,b=sys.argv[1],int(sys.argv[2]),float(sys.argv[3]),float(sys.argv[4]); pat=sys.argv[5].split(','); who=sys.argv[6] if len(sys.argv)>6 else ''
d=sqlite3.connect(f'file:../db/{p}.sqlite?mode=ro',uri=True)
rn,inst,st=d.execute('select run_id,instance_id,started_ms from keystone_run where id=?',(i,)).fetchone()
for t,f,g,pl in d.execute("select t,subsystem||'.'||feature||'.'||type,(select name from bot where bot.guid=event_row.guid),payload from event_row where run_id=? and instance_id=? and t between ? and ? order by t,id",(rn,inst,st+a*1000,st+b*1000)):
    if any(x in f for x in pat) and (not who or who in (g or '')):
        print(round((t-st)/1000,1),f,g,pl.replace(f'"instance_id":{inst},','')[:int(sys.argv[7]) if len(sys.argv)>7 else 380])
