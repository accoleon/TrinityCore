import sqlite3,json,sys,collections
c=sqlite3.connect('file:%s?mode=ro'%sys.argv[1],uri=True); run=c.execute('select max(run_id) from event_row').fetchone()[0]; st={}; out=collections.defaultdict(lambda:dict(deaths=[],wipes=[],forces=0,el=0))
for t,ty,p in c.execute("select t,type,payload from event_row where run_id=? and feature='run' and type in('keystone','keystone_penalty','keystone_forces')",(run,)):
    d=json.loads(p); i=d.get('instance_id')
    if ty=='keystone' and d['result']=='running': st.setdefault(i,(t-d['elapsed_ms'],d['holder'][-2:]))
    if i in st and ty=='keystone_penalty': out[st[i][1]]['deaths'].append(round((t-st[i][0])/1000))
    if i in st and ty=='keystone_forces': out[st[i][1]]['forces']=d.get('forces')
for k in sorted(s[1] for s in st.values()):
    o=out[k]; print(k,'deaths',len(o['deaths']),o['deaths'][:40],'forces',o['forces'])
last=c.execute('select max(t) from event_row').fetchone()[0]; print('now at',{k:round((last-s)/1000) for s,k in list(st.values())[:1]})
