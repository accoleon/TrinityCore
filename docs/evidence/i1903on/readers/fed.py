"""Whether every member had its consumables as its key started, and what it wore: fed.py DB RUN"""
import sys,json,sqlite3
db,run=sys.argv[1],int(sys.argv[2]); c=sqlite3.connect(f'file:{db}?mode=ro',uri=True)
FOOD=(1232917,1219182,1219179,1294727,1284617,1232324,1233713,1233724)
n=0
for ki,inst,s,rt in c.execute('select id,instance_id,started_ms,route from keystone_run where run_id=? order by id',(run,)).fetchall():
    M=c.execute('select guid,name,spec from keystone_member where keystone_run=?',(ki,)).fetchall(); bad=[]
    for g,name,sp in M:
        a=c.execute(f"select t,what,spell,duration_ms from member_aura where run_id=? and guid=? and t<=? and spell in {FOOD} order by t",(run,g,s)).fetchall()
        on={}
        for t,w,sp2,d in a: on[sp2]=(w,(t-s)/1000,d)
        used=c.execute("select t,type,payload from event_row where run_id=? and guid=? and feature='consumable' and t<=? order by t",(run,g,s)).fetchall()
        u=[(round((t-s)/1000,1),ty,json.loads(p).get('category'),json.loads(p).get('result')) for t,ty,p in used if json.loads(p).get('category')=='well_fed']
        ok=any(d and d>=3600000 and w==0 for w,_,d in on.values()); n+=ok
        if not ok: bad.append((name,on,u))
    print(M[0][1][-2:],rt,'start',s,'not seen fed:',bad or 'none')
print('fed',n)
