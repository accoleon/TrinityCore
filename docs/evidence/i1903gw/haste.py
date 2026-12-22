import sqlite3,json,pickle,collections
RT="/home/accoleon/wowmidnight-runtime/evidence/"
S={"pr1":(RT+"i1903ea/party-run-1.sqlite",50),"w1":(RT+"i1903gw/work/run2.sqlite",5),"w2":(RT+"i1903gw/work/run2.sqlite",6)}
for k,(p,r) in S.items():
    c=sqlite3.connect(f"file:{p}?mode=ro",uri=True); L=collections.defaultdict(set)
    for t,g in c.execute("select t,b.name from event e join bot b using(guid) where run_id=? and feature='rotation' and type='lust_order' and payload not like '%refused%'",(r,)): L[g[-2:]].add(t)
    F=pickle.load(open(f"/tmp/gw/g_{k}.pkl","rb"))
    for f in F:
        w=next(iter(f["role"]))[-2:]; f["lust"]=sorted(round((t-f["t0"])/1000,1) for t in L[w] if -45000<t-f["t0"]<200000)
    pickle.dump(F,open(f"/tmp/gw/g_{k}.pkl","wb"))
    print(k,[(next(iter(f["role"]))[-2:],f["lust"],round(f["o"].get("draw_s",-1))) for f in F if f["d"]["seq"]==1])
