import sqlite3,json,sys
c=sqlite3.connect(f'file:{sys.argv[1]}?mode=ro',uri=True); run=c.execute('select max(run_id) from run').fetchone()[0]
st={}
for t,p in c.execute("select t,payload from event where run_id=? and feature='run' and type='keystone'",(run,)):
    d=json.loads(p)
    if d['result']=='running': st.setdefault(d['instance_id'],(t-d['elapsed_ms'],d['holder'][-2:]))
for t,p in c.execute("select t,payload from event where run_id=? and feature='pull' and type='capacity' and json_extract(payload,'$.result')='decide' order by t",(run,)):
    d=json.loads(p); s,k=st[d['instance_id']]; s=(t-s)/1000
    if s<float(sys.argv[2]): print(k,round(s),'pulls',d.get('route_pulls'),'chosen',d['chosen'],'beside',d['beside'],'chance',round(d['proj_death_chance'],2),'max',d.get('max_death_chance'),d.get('reason'),'kill',d.get('proj_kill_s'))
