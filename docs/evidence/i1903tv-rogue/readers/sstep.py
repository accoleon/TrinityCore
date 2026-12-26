import sqlite3,sys,json,collections as C
for db in sys.argv[1:]:
    d=sqlite3.connect(f'file:{db}?mode=ro',uri=True)
    c=C.Counter()
    for p, in d.execute("select payload from event_row e join keystone_member m on m.guid=e.guid and m.spec=261 where feature='encounter' and type='move_ability'"):
        j=json.loads(p);c[(j.get('name'),j.get('why'),j.get('result'),j.get('cast_result'))]+=1
    print(db,'move_ability',c.most_common(12))
    c=C.Counter();y=C.Counter()
    for p, in d.execute("select payload from event_row e join keystone_member m on m.guid=e.guid and m.spec=261 where feature='encounter' and type='walk'"):
        j=json.loads(p)
        if j.get('ready_unused')=='Shadowstep': c[(j['why'],j['unused_why'].split(':')[-1].split('@')[0],)]+=1;y[(j['why'],j['unused_why'].split(':')[-1].split('@')[0],)]+=j['walk_yd']
        else: c['notready/other']+=1
    print('walk',[(k,v,round(y[k])) for k,v in c.most_common(12)])
    print('casts',d.execute("select count(*) from event_row e join keystone_member m on m.guid=e.guid and m.spec=261 where type='cast_verified' and json_extract(payload,'$.spell')=36554").fetchone())
