import sqlite3,json,collections as C,sys
for a in sys.argv[1:]:
    f,r=a.rsplit(':',1); d=sqlite3.connect(f'file:{f}?mode=ro',uri=True); n=0;mn=0;ref=0
    for k,g,st in d.execute('select k.id,m.guid,k.started_ms from keystone_member m join keystone_run k on k.id=m.keystone_run where k.run_id=? and m.spec=71',(r,)).fetchall():
        T=[t for t,p in d.execute("select t,payload from event_row where run_id=? and guid=? and t>? and type='cast_verified' and payload like '%107574%'",(r,g,st)) if json.loads(p).get('spell')==107574]
        e,=d.execute('select max(t) from damage_taken where run_id=? and guid=?',(r,g)).fetchone(); n+=len([t for i,t in enumerate(T) if not i or t-T[i-1]>3000]); mn+=(e-st)/60000
        ref+=d.execute("select count(*) from event_row where run_id=? and guid=? and t>? and type='cast' and payload like '%guard_plan%107574%'",(r,g,st)).fetchone()[0]
    print(f.split('/')[-1],'Avatar casts',n,'a minute',round(n/mn,2),'refused by the guard plan',ref)
