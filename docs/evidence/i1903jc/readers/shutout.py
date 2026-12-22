"""shutout.py DIR...: first Nalorakk pulls (Server.log + bots-events.sqlite of a wave) whose first Echoing Maul found fewer than five players inside, and how they ended."""
import sys,re,sqlite3
T=S=K=0
for w in sys.argv[1:]:
    c=sqlite3.connect(f"file:{w}/bots-events.sqlite?mode=ro",uri=True); run=c.execute("select max(run_id) from run").fetchone()[0]; first={}; o=[]
    for l in open(w+"/Server.log"):
        m=re.search(r"i(\d+) Nalorakk: Echoing Maul marks \d of (\d) players",l)
        if m: first.setdefault(int(m[1]),int(m[2]))
    for i,n in first.items():
        T+=1
        if n<5:
            r=c.execute("select result,(ended_ms-opened_ms)/1000 from encounter where run_id=? and instance_id=? and name='Nalorakk' order by opened_ms limit 1",(run,i)).fetchone()
            r=r or ('not ended',None); S+=1; K+=(r[0]=="kill"); o.append(f"i{i} {n} inside: {r[0] or 'not ended'} {r[1] or '-'} s")
    print(w.split("/")[-1],len(first),"first pulls;",len(o),"short:","; ".join(o))
print("total",T,"short",S,"killed",K)
