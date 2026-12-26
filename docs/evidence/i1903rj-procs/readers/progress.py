"""How far each key had come: creatures engaged and dead by second, the tank's last place and the seconds it stood out of combat. progress.py NAME=DB..."""
import sqlite3,sys,json
for a in sys.argv[1:]:
    n,p=a.split('=');c=sqlite3.connect(f'file:{p}?mode=ro',uri=True);R=c.execute('select max(run_id) from keystone_run').fetchone()[0]
    for k,rt,i,s in c.execute('select id,route,instance_id,started_ms from keystone_run where run_id=?',(R,)).fetchall():
        E=[(round((t-s)/1000),f,y,json.loads(q)) for t,f,y,q in c.execute("select t,feature,type,payload from event_row where run_id=? and instance_id=? and t between ? and ? and feature='pull' order by t",(R,i,s,s+420000))]
        en=[e[0] for e in E if e[2]=='engaged']
        print(n,k,rt,'engaged by 60/120/180/240/300/360/420',[sum(t<=x for t in en) for x in (60,120,180,240,300,360,420)],'last',en[-3:] and en[-1])
