import sqlite3,sys,json,time
c=sqlite3.connect('file:%s?mode=ro'%sys.argv[1],uri=True,timeout=20)
run=c.execute("select max(run_id) from run").fetchone()[0]
now=c.execute("select max(t) from member_sample").fetchone()[0]
for i,inst,st,end in c.execute("select id,instance_id,started_ms,ended_ms from keystone_run where run_id=? order by instance_id",(run,)).fetchall():
    m=c.execute("select guid,name,spec from keystone_member where keystone_run=?",(i,)).fetchall(); g=','.join(str(x[0]) for x in m); nm={x[0]:x[2] for x in m}
    q=lambda ft,r,extra='':c.execute(f"select t,payload,guid from event_row where run_id=? and guid in ({g}) and feature=? and type=? and t>=? {extra} order by t",(run,ft,r,st)).fetchall()
    ch=[(round((t-st)/1000),json.loads(p)) for t,p,_ in q('pull','chain')]
    s=' '.join(f"{p['result']}{p.get('chain') if (p.get('chain') or 0)<99999 else 'C'}@{t}" for t,p in ch if p.get('result') in('begin','stand'))
    d=[(round((t-st)/1000),nm[gu]) for t,p,gu in q('death','died')]
    gd=[round((t-st)/1000) for t,p,_ in q('gate','done')]
    B=c.execute("select id from unit where entry=241812").fetchall(); b=None
    if B:
        ids=','.join(str(x[0]) for x in B); b=c.execute(f"select min(begin_ms),max(end_ms),max(end_by) from creature_combat where run_id=? and instance_id=? and unit in ({ids}) and end_by is not 'x'",(run,inst)).fetchone()
    sp=c.execute("select begin_ms from creature_combat cc join unit u on u.id=cc.unit where cc.run_id=? and instance_id=? and u.entry=245855",(run,inst)).fetchall()
    print(m[0][1][-2:],inst,'now',round((now-st)/1000),s,'| deaths',d,'| gate',gd,'| boss',[round((x-st)/1000) if x else None for x in b[:2]] if b else None,'| spirits',[round((x[0]-st)/1000) for x in sp])
