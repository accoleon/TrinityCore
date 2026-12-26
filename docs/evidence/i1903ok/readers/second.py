import sqlite3,json,sys,math,collections as C
db,inst,A,B=sys.argv[1],int(sys.argv[2]),int(sys.argv[3]),int(sys.argv[4]); d=sqlite3.connect(f'file:{db}?mode=ro',uri=True); run=d.execute('select max(run_id) from keystone_run').fetchone()[0]
ki,st=d.execute('select id,started_ms from keystone_run where run_id=? and instance_id=?',(run,inst)).fetchone()
M=dict(d.execute('select guid,spec from keystone_member where keystone_run=?',(ki,)).fetchall()); tank=next(g for g,s in M.items() if s in(268,250,66,73,104,581))
print('key',inst,[(round((t-st)/1000,1),M.get(g),round(json.loads(p)['stand_yd']),round(json.loads(p).get('puller_yd') or 0)) for t,g,p in d.execute("select t,guid,payload from event_row where run_id=? and instance_id=? and type='chain' and payload like '%\"ahead\"%' and t>? order by t",(run,inst,st+60000))])
for t,p in d.execute("select t,payload from event_row where run_id=? and instance_id=? and feature='pull' and type='engaged' and t between ? and ?",(run,inst,st+A*1000,st+B*1000)):
    j=json.loads(p)
    if not j.get('in_pack'): print(' woken',round((t-st)/1000,1),p[:420])
def at(x,t): return d.execute('select x/100.0,y/100.0,hp*100/max_hp from member_sample where run_id=? and guid=? and t<=? order by t desc limit 1',(run,x,t)).fetchone()
for s in range(A,B,2):
    t=st+s*1000; T=at(tank,t); row=f' {s} T({T[0]:.0f},{T[1]:.0f}) {T[2]:.0f}%'
    for g,sp in M.items():
        if g==tank: continue
        p=at(g,t); n=d.execute('select count(*),coalesce(sum(damage),0) from damage_taken where run_id=? and guid=? and t between ? and ?',(run,g,t,t+2000)).fetchone()
        row+=f' | {sp} d{math.dist(p[:2],T[:2]):.0f} {p[2]:.0f}% {n[0]}x{n[1]//1000}k'
    print(row)
