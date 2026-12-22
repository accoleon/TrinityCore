import sqlite3,json,collections
RUN={'r10.sqlite':5,'r11.sqlite':2}
HM='The Hoardmonger'
def pulls(db,run=None,lv=24):
    c=sqlite3.connect(f'file:{db}?mode=ro',uri=True); R=run or RUN.get(db.split('/')[-1]) or c.execute("select max(run_id) from encounter where name=?",(HM,)).fetchone()[0]
    K={}
    for t,g,p in c.execute("select t,guid,payload from event where run_id=? and feature='run' and type='keystone' order by t",(R,)):
        d=json.loads(p)
        if d['result']=='running': K[(d['instance_id'])]=(t,d['level'])
    for i,ins,a,b,res in c.execute("select id,instance_id,opened_ms,ended_ms,result from encounter where run_id=? and name=? order by 3",(R,HM)).fetchall():
        if K.get(ins,(0,0))[1]!=lv: continue
        nm={g:(n,ro) for g,n,ro in c.execute("select guid,name,role from encounter_player where encounter=?",(i,))}
        yield c,R,i,a,b,res,nm,K[ins][0]
def ev(c,R,nm,a,b,where):
    q=','.join(map(str,nm))
    for t,g,ty,p in c.execute(f"select t,guid,type,payload from event indexed by event_guid_t where run_id=? and guid in({q}) and t between ? and ? and ({where}) order by t,id",(R,a,b)): yield t,g,ty,json.loads(p)
