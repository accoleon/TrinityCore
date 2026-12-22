# health of each member as bellow N hits it (its hit's rows carry the health left), the hit, and deaths within 8 s; the healer's mana spell share before it
import json,sqlite3,sys,collections,statistics as st
c=sqlite3.connect(f"file:{sys.argv[1]}?mode=ro",uri=True); run=sys.argv[2]; seen=set(); R=collections.defaultdict(list); Dd=collections.Counter()
for e,a,b,res in c.execute("select id,opened_ms,ended_ms,result from encounter where run_id=? and encounter_id=3207 order by opened_ms",(run,)).fetchall():
    m=dict(c.execute("select guid,name from encounter_player where encounter=?",(e,)))
    if not m or frozenset(m) in seen: continue
    seen.add(frozenset(m)); q=','.join(map(str,m)); last={}
    d=c.execute(f"select min(t) from event where run_id=? and guid in({q}) and type='died' and t between ? and ?",(run,a,b)).fetchone()[0]
    for t,g,p in c.execute(f"select t,guid,payload from event where run_id=? and guid in({q}) and t between ? and ? and type='taken' and (payload like '%\"spell\":1235125,%' or payload like '%\"spell\":1234681,%') order by t",(run,a,(d or b)+300)):
        j=json.loads(p); x=(t-a)/1e3; n=round((x-8)/40.1)+1
        if j.get('kind')=='periodic' or (g,n) in last: continue
        last[g,n]=1; R[n,m[g][:6]].append(((j['hp']+j['damage'])/j['max_hp']*100,j['damage']/j['max_hp']*100))
        if c.execute("select 1 from event where run_id=? and guid=? and type='died' and t between ? and ?",(run,g,t-200,t+8000)).fetchone(): Dd[n,m[g][:6]]+=1
print('==',run)
for n in range(2,8):
    print(' bellow',n,'; '.join(f"{w} {st.median(v[0] for v in R[n,w]):.0f}% hit {st.median(v[1] for v in R[n,w]):.0f} died {Dd[n,w]}/{len(R[n,w])}" for w in('Viadok','Kukoka','Tuflas','Tretra','Saedra') if R[n,w]))
