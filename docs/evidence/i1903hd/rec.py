"""Recovery, floor and death rows of one party (DB INSTANCE), seconds from the first."""
import sqlite3,sys,json
d=sqlite3.connect('file:%s?mode=ro'%sys.argv[1],uri=True);inst=int(sys.argv[2])
n=dict(d.execute("select guid,name from bot")) if d.execute("select count(*) from sqlite_master where name='bot'").fetchone()[0] else {}
t0=None
K=('call','why','dead','dead_ms','last_death_ms','waits_for','waited_for','encounter','all_dead','wipe','seconds','since_wipe_s','regroup_yd','revival_threat','state','how','resetting_entry','x','y')
for t,g,f,ty,p in d.execute("select t,guid,feature,type,payload from event where feature in('recovery','floor','wipe') or type in ('atboss') order by id"):
    j=json.loads(p)
    if j.get('instance_id',inst)!=inst: continue
    t0=t0 or t
    print('%6.1f %s %s.%s %s'%((t-t0)/1000,n.get(g,g),f,ty,' '.join('%s=%s'%(k,round(j[k],1) if isinstance(j[k],float) else j[k]) for k in K if k in j)))
