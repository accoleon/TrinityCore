import sqlite3,json,sys
c=sqlite3.connect(f'file:{sys.argv[1]}?mode=ro',uri=True)
M={}
for k,g,n in c.execute('select keystone_run,guid,name from keystone_member'): M.setdefault(k,[]).append((g,n[-2:]))
for k,run,inst in c.execute('select id,run_id,instance_id from keystone_run').fetchall():
    if k not in M: continue
    r=c.execute("select begin_ms,end_ms from creature_combat b join unit u on u.id=b.unit where u.name='Loa Speaker Nanea' and b.run_id=? and b.instance_id=? order by begin_ms desc limit 1",(run,inst)).fetchone()
    if not r or not r[1]: print(M[k][0][1],'no yield'); continue
    b,e=r; q=','.join(str(g) for g,_ in M[k]); w=[]
    for t,p in c.execute(f"select t,payload from event_row where type in('leftover','carry') and guid in ({q}) and t between ? and ? order by t",(b+50000,e+60000)):
        j=json.loads(p)
        if j['result'] in('walk_on','stays_far','refused','gather','fight_long','dead','pulled_back'): w.append((round((t-b)/1000,1),j['result'],j.get('why',''),round(j['health']/489602,1) if 'health' in j else '',round(j.get('death_s',0),1),round(j.get('out_of_reach_s',-1),1)))
    nal=c.execute("select begin_ms from creature_combat b join unit u on u.id=b.unit where u.name='Nalorakk' and b.run_id=? and b.instance_id=? order by b.begin_ms limit 1",(run,inst)).fetchone()
    print(M[k][0][1],'yield',round((e-b)/1000,1),'yield->nal',nal and round((nal[0]-e)/1000,1),*[x for x in w if x[1]!='refused' or 'summoner' in x[2] or x[2].endswith('far')])
