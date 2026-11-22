import sqlite3, sys, json, collections
W=sys.argv[1]
c=sqlite3.connect('file:'+W+'?mode=ro',uri=True)
groups=['Party-0-00000000000%d'%i for i in range(1,6)]
res={}
for g in groups:
    mem=[r[0] for r in c.execute("select distinct guid from event where feature='run' and type='enter' and json_extract(payload,'$.group')=? and guid is not null",(g,))]
    q=','.join(map(str,mem))
    E=c.execute("select min(t) from event where feature='run' and type='enter' and json_extract(payload,'$.group')=?",(g,)).fetchone()[0]
    K=c.execute("select min(t) from event where type='kill' and feature='pull' and json_extract(payload,'$.name')='Baron Ashbury' and json_extract(payload,'$.group')=?",(g,)).fetchone()[0]
    end=K or 10**15
    y=c.execute(f"select count(*), max(y) from event where guid in ({q}) and map=33 and y>2163 and t>=? and t<?",(E,end)).fetchone()
    at=c.execute(f"select count(*) from event where guid in ({q}) and feature='navlink' and type='areatrigger' and json_extract(payload,'$.trigger')=5572 and json_extract(payload,'$.what')='enter' and t>=? and t<?",(E,end)).fetchone()[0]
    at_all=c.execute(f"select count(*) from event where guid in ({q}) and feature='navlink' and type='areatrigger' and json_extract(payload,'$.trigger')=5572 and json_extract(payload,'$.what')='enter' and t>=?",(E,)).fetchone()[0]
    door=collections.Counter(); 
    for d,v in c.execute(f"select json_extract(payload,'$.door_spawn'), json_extract(payload,'$.via') from event where guid in ({q}) and feature='door' and type='cut' and t>=?",(E,)): door[(d,v)]+=1
    around=collections.Counter()
    for d,v in c.execute(f"select json_extract(payload,'$.door_spawn'), json_extract(payload,'$.via') from event where feature='door' and type='around' and guid in ({q}) and t>=?",(E,)): around[(d,v)]+=1
    rej=c.execute(f"select count(*) from event where guid in ({q}) and feature='steer' and type='walk_reject' and t>=?",(E,)).fetchone()[0]
    # holds on door 224816
    rows=c.execute(f"select guid,t from event where guid in ({q}) and feature='door' and type='cut' and json_extract(payload,'$.door_spawn')=224816 and t>=? order by guid,t",(E,)).fetchall()
    spans=[];cur=None
    for gu,t in rows:
        if cur and cur[0]==gu and t-cur[2]<=10000: cur[2]=t
        else:
            if cur: spans.append(cur)
            cur=[gu,t,t]
    if cur: spans.append(cur)
    holds=[]
    for gu,a,b in spans:
        p=c.execute("select x,y from event where guid=? and t=? limit 1",(gu,b)).fetchone()
        nxt=c.execute("select t from event where guid=? and t>? and map=33 and ((x-?)*(x-?)+(y-?)*(y-?))>4 order by t limit 1",(gu,b,p[0],p[0],p[1],p[1])).fetchone()
        holds.append(round(((nxt[0] if nxt else b)-a)/1000.0,1))
    print(g,'y>2163 before Ashbury',y,'| at5572 enter before',at,'(whole run',at_all,') | door cut',dict(door),'| around',dict(around),'| walk_reject',rej,'| 224816 hold s',sorted(holds))
