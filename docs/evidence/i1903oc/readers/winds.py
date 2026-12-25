import sqlite3,json,sys
d=sqlite3.connect(f'file:{sys.argv[1]}?mode=ro',uri=True); run=int(sys.argv[2])
for i,r,st in d.execute("select instance_id,route,started_ms from keystone_run where run_id=? order by route,instance_id",(run,)).fetchall():
    w=set()
    for t,p in d.execute("select t,payload from event_row where run_id=? and instance_id=? and feature='shelter' and type='phase' order by t",(run,i)):
        j=json.loads(p)
        if 'ms_until_calm' not in j: continue
        w.add(round((t+j['ms_until_calm']-st)/1000-11.2))
    s=[]
    for x in sorted(w):
        if not s or x-s[-1]>5: s.append(x)
    dr=[]
    for t,p in d.execute("select t,payload from event_row where run_id=? and instance_id=? and feature='pull' and type='chain' order by t",(run,i)):
        j=json.loads(p)
        if j['result'] in('begin','stand','shelter','done','end') and j.get('chain') : dr.append((round((t-st)/1000),j['result'],j['chain'],j.get('living') or j.get('alive')))
    print(r,i,'winds',s); print('    ',[x for x in dr if x[2]%1000>150 or 1][:24])
