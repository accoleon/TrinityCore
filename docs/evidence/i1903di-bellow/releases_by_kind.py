# releases_by_kind.py DB...: guard_spent rows of builds that judged the cooldown after the use. Rows of a cooldown with charges or a shortened recovery
# (Celestial Infusion 1241059, Vampiric Blood 55233) cannot be told from free uses there; the others are counted apart, with the lowest health in the 4 s after.
import sqlite3,sys,json,collections as C
UNSURE={1241059,55233}
for f in sys.argv[1:]:
    db=sqlite3.connect(f'file:{f}?mode=ro',uri=True); R=db.execute("select max(run_id) from keystone_run").fetchone()[0]
    secs=sum((b-a)/1000 for a,b in db.execute("select k.started_ms,(select max(t) from event_row e where e.run_id=k.run_id and e.instance_id=k.instance_id) from keystone_run k where k.run_id=? and k.started_ms is not null",(R,)))
    dead=db.execute("select count(*) from event_row where run_id=? and feature='death' and type='died'",(R,)).fetchone()[0]
    n=C.Counter()
    for t,g,p in db.execute("select t,guid,payload from event_row where run_id=? and type='guard_spent'",(R,)).fetchall():
        d=json.loads(p)
        if d['spell'] in UNSURE: n['cannot be told']+=1; continue
        lo=db.execute("select min(100.0*hp/max_hp) from member_sample where run_id=? and guid=? and t between ? and ? and max_hp>0",(R,g,t,t+4000)).fetchone()[0] or 0
        n['other, own lowest under 50' if lo<50 else 'other, own lowest 50 or more']+=1
    o=sum(v for k,v in n.items() if k!='cannot be told')
    print(f.split('/')[-1],round(secs),'key seconds, deaths',dead,dict(n),'others per 1000 s %.1f'%(1000*o/secs))
