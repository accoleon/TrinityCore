import sqlite3,json,sys
db=sqlite3.connect('file:/home/accoleon/.claude-personal/jobs/25936b7b/tmp/no.sqlite?mode=ro&immutable=1',uri=True)
for i,inst,o,e in db.execute("select id,instance_id,opened_ms,ended_ms from encounter where run_id=3 and id in (5,6,7,8,9,14)").fetchall():
    print('== enc',i)
    for t,p in db.execute("select t,payload from event where run_id=3 and feature='controller' and type='cooldown_plan' and t between ? and ? order by t",(o-2000,e)):
        d=json.loads(p)
        if d.get('instance')!=inst: continue
        print(f"{(t-o)/1000:7.1f}",json.dumps({k:(round(v,1) if isinstance(v,float) else v) for k,v in d.items() if k not in('instance','party') and v not in(0,'')}))
