import sqlite3,json,collections as C
for db in('ol','om'):
    d=sqlite3.connect(f'file:{db}.sqlite?mode=ro',uri=True); run=d.execute('select max(run_id) from keystone_run').fetchone()[0]; c=C.Counter(); ch=C.defaultdict(list); bh=C.Counter()
    for inst,st,ki in d.execute("select instance_id,started_ms,id from keystone_run where run_id=? and route='log-24460440' order by 1",(run,)).fetchall():
        M={s:g for g,s in d.execute('select guid,spec from keystone_member where keystone_run=?',(ki,))}
        for g,s in ((M[268],'tank'),(M[65],'pal')):
            for t,ty,p in d.execute("select t,type,payload from event_row where run_id=? and guid=? and type in('order','blow_heal','cast_verified','cast_unverified','defensive','guard_spent','external_cast') and t between ? and ?",(run,g,st+30000,st+130000)):
                j=json.loads(p)
                if ty=='order' and j.get('kind')=='guard' and j.get('state') in('expired','missed','refused','landed'): c[s,j.get('spell') or j.get('action'),j['state'],j.get('reason'),j.get('held')]+=1
                if ty=='blow_heal': bh[j.get('what')]+=1
                if ty!='order' and j.get('spell') in(1241059,6940): ch[inst,j['spell']].append(round((t-st)/1000))
    print(db,bh); [print('  ',k,v) for k,v in c.most_common(28)]
    for k,v in sorted(ch.items()): print('  ',k,sorted(set(v)))
