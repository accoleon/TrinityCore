# Each Slash on a member: cycle second, the member's place against Zul'jarra and the Echo, the cover order that ran, chain index
import re,sys,json,sqlite3,math,collections as C
db,log=sys.argv[1:3]; c=sqlite3.connect(f"file:{db}?mode=ro",uri=True); run=c.execute("select max(run_id) from run").fetchone()[0]
g={n:i for i,n in c.execute("select guid,name from bot")}
off={i:o for i,o in c.execute("select instance_id,opened_ms from encounter where run_id=? and name='Nalorakk'",(run,))}
eng={}; last={}; rows=[]
for l in open(log):
    m=re.search(r"\[(\d+)\] i(\d+) Nalorakk: engaged by",l)
    if m: eng[m[2]]=int(m[1])
    m=re.search(r"\[(\d+)\] i(\d+) Echo of Nalorakk Creature-\S*-(\w+): Spectral Slash 1255577 on (\w+) at ([\d.]+)",l)
    if m and m[2] in eng and int(m[2]) in off: rows.append((int(m[1]),m[2],m[3][-3:],m[4],float(m[5])))
n=C.Counter(); sec=C.Counter(); why=C.Counter()
for t,i,e,q,yd in rows:
    s=(t-eng[i])/1000; T=off[int(i)]+t-eng[i]
    prev=last.get((i,q)); chain=prev and t-prev[0]<4500; same=chain and prev[1]==e; last[i,q]=(t,e)
    k="first" if not chain else "again, same Echo" if same else "again, other Echo"; n[k]+=1
    if chain: continue
    sec[int(((s-5)%65)//5*5)]+=1
    ow=c.execute("select payload from event where run_id=? and guid=? and feature in('owner','steer') and t between ? and ? order by t desc limit 1",(run,g[q],T-2500,T+50)).fetchone()
    p=json.loads(ow[0]) if ow else {}
    why[p.get("caller") or p.get("owner") or "none"]+=1
print(dict(n)); print("first touches by second after a cycle's first Maul:",sorted(sec.items())); print(why.most_common(14))
