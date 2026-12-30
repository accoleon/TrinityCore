import sqlite3,json,sys,collections
db=sqlite3.connect('file:/home/accoleon/wowmidnight/stacks/active/i2041cd/logs/worldserver/bots-events.sqlite?mode=ro',uri=True)
suf=sys.argv[1]
run=db.execute('select max(run_id) from run').fetchone()[0]
code=dict(ab=89200,ec=89201,id=89205,of=89206,ug=89383,ak=91452,el=92396,im=88977,on=86738,up=87394,ar=86744,es=92025,it=90549,ov=90821,uz=92451)
rows=[]
for g,n in db.execute("select guid,name from bot where name like 'Wol%'||?",(suf,)):
    q=code[n[3:5]]; t0=None; done=None; ms=dc=0; objs=[]; last=None; deaths=0
    for t,f,ty,p in db.execute("select t,feature,type,payload from event_row where guid=? and run_id=? and subsystem='Guide' order by t,id",(g,run)):
        d=json.loads(p)
        dq=d.get('quest') or d.get('quest_id')
        if f=='step' and ty=='open' and d.get('quest_id')==q and t0 is None: t0=t
        if dq!=q: 
            continue
        if ty=='turned_in' and done is None: done=t
        if ty=='mechanic_skip': ms+=1; objs.append('SKIP%s'%d.get('objective'))
        if ty=='direct_credit': dc+=1; objs.append('DIRECT%s'%d.get('creature'))
        if ty=='objective': objs.append('%s:%s/%s@%d'%(d['objective'],d['to'],d['required'],(t-(t0 or t))/1000))
        if done is None: last=(f+'.'+ty,p[:230])
    rows.append((q,n,('%d s'%((done-t0)/1000)) if done else 'NOT IN',ms,dc,' '.join(objs[-14:]),last if not done else ''))
for r in sorted(rows): print(*r[:5],r[5],r[6],sep=' | ')
