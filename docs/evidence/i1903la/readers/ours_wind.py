"""ours_wind.py DB RUN: Harsh Winds 1252825 on our parties: ticks a wind with the least world x they landed at, ticks landed before x 4369, and swings of the three
creatures that never swing. Parties are named by their suffix."""
import sqlite3,json,sys,collections as C
c=sqlite3.connect(f"file:{sys.argv[1]}?mode=ro",uri=True); run=int(sys.argv[2]) or c.execute("select max(run_id) from event").fetchone()[0]; N=dict(c.execute("select guid,name from bot")); t0=c.execute("select min(t) from event where run_id=?",(run,)).fetchone()[0]
W=C.defaultdict(list); sw=C.Counter(); sh=C.Counter()
for t,g,x,y,p in c.execute("select t,guid,x,y,payload from event where run_id=? and feature='damage' and type='taken' and (payload like '%\"spell\":1252825%' or payload like '%\"source_entry\":245145%' or payload like '%\"source_entry\":248666%' or payload like '%\"source_entry\":244759%') order by t",(run,)):
    d=json.loads(p); s=N.get(g,"?")[-2:]
    if d["spell"]==1252825: W[s].append(((t-t0)/1e3,x,y))
    elif not d["spell"]: sw[d["source_entry"]]+=1
    elif d["spell"]==1246847: sh[d["outcome"]]+=1
for s,v in sorted(W.items()):
    w=[]
    for t,x,y in v:
        if w and t-w[-1][0]<12: w[-1][1]+=1; w[-1][2]=min(w[-1][2],x)
        else: w.append([t,1,x])
    print(s,"ticks",len(v),"before x 4369:",sum(x<4369 for _,x,_ in v),"winds",[(round(t),n,round(x)) for t,n,x in w])
st=C.defaultdict(set)
for t,g,x,y in c.execute("select t,guid,x,y from event where run_id=? and map=2825 and x between 4333 and 4369 and y between -5660 and -5560",(run,)): st[N.get(g,"?")[-2:]].add((g,t//1000))
print("member-seconds seen in the open snow at x 4333 to 4369:",{s:len(v) for s,v in sorted(st.items())})
print("swings by 245145, 248666, 244759:",dict(sw),"| Shoot outcomes:",dict(sh)); print("run",run,"rows",c.execute("select count(*) from event where run_id=?",(run,)).fetchone()[0])
print("creatures fought:",{e:n for e,n in c.execute("select json_extract(payload,'$.target_entry') e,count(*) from event where run_id=? and feature='damage' and type='done' and json_extract(payload,'$.target_entry') in (245145,248666,241869,241876,245143,250478) group by 1",(run,))})
