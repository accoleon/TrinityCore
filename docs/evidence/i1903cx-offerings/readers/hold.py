"""Every change of what keeps the boss from the carried pack, and who fights then.  hold.py DB RUN [FROM TO]"""
import sqlite3,json,sys
db=sys.argv[1];R=int(sys.argv[2]);F,T=(int(sys.argv[3]),int(sys.argv[4])) if len(sys.argv)>4 else (215,330)
c=sqlite3.connect(f'file:{db}?mode=ro',uri=True)
for n,(kid,inst,st) in enumerate(c.execute("select id,instance_id,started_ms from keystone_run where run_id=? order by id",(R,)).fetchall(),1):
    print('KEY',n)
    prev=None
    for t,p in c.execute("select t,payload from event_row where run_id=? and instance_id=? and t between ? and ? and type='leftover' order by t",(R,inst,st+F*1000,st+T*1000)):
        d=json.loads(p); k=(d.get('result'),d.get('why'))
        if k==prev: continue
        prev=k
        print(f"  {(t-st)/1000:.1f} {d.get('result')} {d.get('why','')} n{d.get('creatures')} ch{d.get('chance',-1):.2f} add{d.get('added_chance',-1):.2f} max{d.get('max_chance',-1):.2f} kill{d.get('proj_kill_s',-1):.0f} sum{d.get('summoner','')} low{d.get('lowest_hp_pct','')} tank{d.get('tank_hp_pct','')}")
    a=c.execute("select u.entry,u.name,begin_ms,end_ms from creature_combat cc join unit u on u.id=cc.unit where run_id=? and instance_id=? and begin_ms>? order by begin_ms",(R,inst,st+200000)).fetchall()
    print('   fights:',' | '.join(f"{nm} {e} {(b-st)/1000:.0f}-{(x-st)/1000:.0f}" if x else f"{nm} {e} {(b-st)/1000:.0f}-" for e,nm,b,x in a))
