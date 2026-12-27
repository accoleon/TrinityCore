import sqlite3,sys,time
db,N,secs=sys.argv[1],int(sys.argv[2]),float(sys.argv[3]); t0=time.time(); n=0; last=0
while time.time()-t0<secs:
    time.sleep(5)
    try:
        c=sqlite3.connect(f'file:{db}?mode=ro',uri=True,timeout=20)
        K=c.execute("select distinct k.id,k.instance_id,k.started_ms from keystone_run k join keystone_member m on m.keystone_run=k.id").fetchall()
        n=0;dead=0
        for k,i,st in K:
            if c.execute("select 1 from event_row where instance_id=? and feature='pull' and type='pull' and t>? and json_extract(payload,'$.result')='cleared' and json_extract(payload,'$.pull_n')>=2 limit 1",(i,st)).fetchone(): n+=1
            elif c.execute("select count(distinct guid) from damage_taken where killed=1 and t>? and guid in (select guid from keystone_member where keystone_run=?)",(st,k)).fetchone()[0]>=5: dead+=1
        c.close()
    except sqlite3.Error as e: print('db',e); continue
    if time.time()-t0-last>30: last=time.time()-t0; print(f'{last:.0f} s: keys {len(K)}, cleared {n}, wiped {dead}',flush=True)
    if len(K)>=N and n+dead>=N: break
print(f'ended {time.time()-t0:.0f} s after the staging: keys {len(K)}, cleared {n}, wiped {dead}')
