import sqlite3,sys,math,statistics as S,collections
f,run=sys.argv[1],int(sys.argv[2]); c=sqlite3.connect('file:%s?mode=ro'%f,uri=True); out=collections.defaultdict(list)
for k,inst,st,rt in c.execute('select id,instance_id,started_ms,route from keystone_run where run_id=? order by route,instance_id',(run,)).fetchall():
    M=c.execute('select guid,role,name from keystone_member where keystone_run=?',(k,)).fetchall(); tk=[g for g,r,n in M if r=='tank'][0]; P=collections.defaultdict(dict)
    for t,g,x,y in c.execute('select t,guid,x,y from member_sample where run_id=? and instance_id=? and t between ? and ?',(run,inst,st+80000,st+145000)): P[(t-st)//5000][g]=(x/100,y/100)
    print(rt[4:],M[0][2][-2:],' '.join(f"{q*5}:{S.median([math.dist(p[g],p[tk]) for g in p if g!=tk]):.0f}" for q,p in sorted(P.items()) if tk in p and len(p)>1))
