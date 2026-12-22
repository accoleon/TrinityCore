# who the Bonespike Slam 1235129 hit, by pull: slam_hits.py DB RUN
import json,sqlite3,sys,collections
c=sqlite3.connect(f"file:{sys.argv[1]}?mode=ro",uri=True); run=sys.argv[2]; seen=set()
for e,a,b,res in c.execute("select id,opened_ms,ended_ms,result from encounter where run_id=? and encounter_id=3207 order by opened_ms",(run,)).fetchall():
    m=dict(c.execute("select guid,name from encounter_player where encounter=?",(e,)))
    if not m or frozenset(m) in seen: continue
    seen.add(frozenset(m)); q=','.join(map(str,m)); out=[]
    for t,g,p in c.execute(f"select t,guid,payload from event where run_id=? and guid in({q}) and type='taken' and t between ? and ? and payload like '%\"spell\":1235129,%' order by t",(run,a,b)):
        j=json.loads(p); out.append(f"{(t-a)/1e3:.0f} {m[g][:6]} {j['original']/1e3:.0f}k->{j['damage']/1e3:.0f}k")
    print(next(iter(m.values()))[-2:],res,out)
