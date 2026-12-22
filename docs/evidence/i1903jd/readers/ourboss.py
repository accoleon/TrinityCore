import sqlite3,json,collections as C,sys
db='/home/accoleon/wowmidnight-runtime/evidence/i1903jd/work/w2.sqlite'
c=sqlite3.connect(f'file:{db}?mode=ro',uri=True)
for enc in map(int,sys.argv[1:]):
    o,z=c.execute('select opened_ms,ended_ms from encounter where id=?',(enc,)).fetchone()
    P=[];T=[]
    tank=c.execute('select guid from encounter_player where encounter=? and spec=268',(enc,)).fetchone()[0]
    g=[x[0] for x in c.execute('select guid from encounter_player where encounter=?',(enc,))]
    for t,p in c.execute(f"select t,payload from event where run_id=6 and guid in ({','.join(map(str,g))}) and feature='spacing' and type='posture' and t between ? and ?",(o,z)):
        d=json.loads(p)
        if d.get('what')=='geometry' and d.get('target')=='Sentinel of Winter': P.append(((t-o)/1000,d['target_x'],d['target_y'],d['target_facing']))
    for t,x,y in c.execute("select t,x,y from event where run_id=6 and guid=? and x is not null and t between ? and ?",(tank,o,z)): T.append(((t-o)/1000,x,y))
    print('==',enc,round((z-o)/1000))
    def near(L,t,tol=2.5):
        q=min(L,key=lambda v:abs(v[0]-t),default=None); return q if q and abs(q[0]-t)<=tol else None
    for cyc in range(6):
        row=[]
        for t in (7,13,16,19,22,25.2,28.2,31,36,41,46,50,55,60):
            TT=t+63.1*cyc
            if TT>(z-o)/1000: break
            b=near(P,TT); k=near(T,TT,1.5)
            row.append(f"{t}:{'(%.0f,%.0f)'%b[1:3] if b else '-'}T{'(%.0f,%.0f)'%k[1:3] if k else '-'}")
        if row: print('   c',cyc+1,' '.join(row))
