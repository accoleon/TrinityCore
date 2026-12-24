import sqlite3,statistics as st,random,sys
sys.path.insert(0,'/tmp/i1903cn')
R={}
for n,run in (('lq15',4),('lq16',4),('lq17',4),('lq18',4),('w1',5)):
    q=sqlite3.connect(f"file:/tmp/i1903cn/{n}.sqlite?mode=ro",uri=True)
    K=[];M=[];res=[]
    keys=q.execute("select instance_id,started_ms from keystone_run where run_id=?",(run,)).fetchall()
    for i,o,e,r in q.execute("select instance_id,opened_ms,ended_ms,result from encounter where run_id=? and encounter_id=3207",(run,)):
        if (i,) not in [(a,) for a,_ in keys]: continue
        res.append(r)
        if r=='kill': K.append((e-o)/1000)
        c=[x[1] for x in q.execute("pragma table_info(member_sample)")]
        g=[x[0] for x in q.execute("select m.guid from keystone_member m join keystone_run k on k.id=m.keystone_run where k.run_id=? and k.instance_id=? and m.name like 'Brae%'",(run,i))]
        pw=[x for x in c if 'power' in x or 'mana' in x]
        if pw and r=='kill':
            v=q.execute(f"select {','.join(pw)} from member_sample where run_id=? and guid=? and t<=? order by t desc limit 1",(run,g[0],e)).fetchone(); M.append(v)
    print(n,'kill s',sorted(round(x) for x in K),'median',round(st.median(K)),[r for r in res if r!='kill'],pw,M)
