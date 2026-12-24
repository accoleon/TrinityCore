import sys
from lib import *
q=db(sys.argv[1]); un=dict(q.execute("select id,name from unit"))
for kid in map(int,sys.argv[2:]):
    s=ourside(kid,sys.argv[1]); st=s.start; i=s.inst
    print("== key",kid)
    for (u,a,b,x,y) in q.execute("select s.unit,min(t),max(t),avg(x),avg(y) from creature_sample s join unit u on u.id=s.unit where u.entry=245567 and s.instance_id=? and t<? group by 1 order by 2",(i,st+130000)):
        fin=[round((t-st)/1000,1) for t,p in q.execute("select t,payload from event_row where instance_id=? and type='enemy_cast' and payload like '%1238801%' and t between ? and ?",(i,a,b+500))]
        o=[(round((t-st)/1000,1),s.sp.get(g,'?')[:4]) for t,g in q.execute("select t,guid from event_row where type='order' and json_extract(payload,'$.target_entry')=245567 and json_extract(payload,'$.state')='issued' and t between ? and ? order by t",(a-2000,b)) if g in s.sp]
        tk=[(z[3],z[4]) for z in s.hp["Brewmaster"] if abs(z[0]-(a-st)/1000-3)<.8]
        print("   effigy",round((a-st)/1000,1),"-",round((b-st)/1000,1),"at",round(x/100),round(y/100),"striker yd",round(math.dist((x/100,y/100),(4279.9,-5091))),"tank yd",tk and round(math.dist(tk[0],(x/100,y/100))),"finishes",sorted(set(fin)),"orders",o[:5])
    fe=sorted({round((t-st)/1000) for t, in q.execute("select t from event_row where instance_id=? and type='enemy_cast_begin' and payload like '%1238687%'",(i,))}); print("   feast begins",[x for x in fe if x<130])
    for t,w in sorted(s.death)[:7]:
        if t>125: continue
        v=[x for x in s.taken if x[1]==w and t-4<x[0]<=t+.1]; c=collections.Counter()
        for x in v: c[(str(x[5])[:9],s.name(x[2])[:12])]+=x[3]
        mh=[z for z in s.hp[w] if t-4<z[0]<=t]
        print("   death",round(t,1),w[:5],"maxhp",round(max([z[2] for z in mh] or [0])/1e6,2),"hp4s",round((mh[0][1]/1e6 if mh else 0),2),[(a,b,round(n/1e6,2)) for (a,b),n in c.most_common(4)])
