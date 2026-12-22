"""slashes.py DIR: every Spectral Slash of the first pulls: party, second, seconds after the cycle's last boss cast, member, chain, what threw it before (Onslaught 1297794 within 2 s, another Slash within 4.5 s)
and which layer moved the member in the last 1.5 s."""
import sys,os,re,json,sqlite3,collections as C
w=sys.argv[1]; c=sqlite3.connect(f"file:{w}/bots-events.sqlite?mode=ro",uri=True); run=int(open(w+"/run.txt").read()) if os.path.exists(w+"/run.txt") else c.execute("select max(run_id) from encounter").fetchone()[0]
R={250:"",268:"Brew",264:"Resto",103:"Feral",71:"Arms",260:"Outlaw"}
enc={i:(o,z) for i,o,z in c.execute("select instance_id,min(opened_ms),min(ended_ms) from encounter where run_id=? and name='Nalorakk' and ended_ms>opened_ms+3000 group by 1",(run,))}
g={}; sp={}
for n,i,s in c.execute("select name,guid,spec from encounter_player"): g[n]=i; sp[n]=R.get(s,str(s))
eng={}; cast={}; last={}; why=C.Counter()
for l in open(w+"/Server.log",errors="replace"):
    m=re.search(r"\[(\d+)\] i(\d+) (.*)",l)
    if not m: continue
    t,i,s=int(m[1]),int(m[2]),m[3]
    if "Nalorakk: engaged by" in s: eng.setdefault(i,t)
    if i not in enc or i not in eng or t-eng[i]>enc[i][1]-enc[i][0]: continue
    q=re.search(r"cycle step \d+ \((\d)\) starts",s)
    if q: cast[i]=("Maul Onsl Slam Fury".split()[int(q[1])],t)
    q=re.search(r"Echo of Nalorakk Creature-\S*-(\w+): Spectral Slash 1255577 on (\w+) at ([\d.]+)",s)
    if not q: continue
    n=q[2]; T=enc[i][0]+t-eng[i]; prev=last.get((i,n)); chain=prev and t-prev[0]<4500; last[i,n]=(t,q[1])
    kb=c.execute("select t,payload from event where run_id=? and guid=? and feature='knockback' and type='started' and t between ? and ? order by t desc limit 1",(run,g[n],T-2500,T-50)).fetchone()
    k=json.loads(kb[1])["spell"] if kb else None
    ow=[json.loads(p) for p, in c.execute("select payload from event where run_id=? and guid=? and feature in('owner','steer','move') and t between ? and ? order by t desc limit 4",(run,g[n],T-1500,T+20))]
    ow=[p.get("caller") or p.get("why") or p.get("owner") for p in ow]
    ph=cast.get(i,("pull",eng[i])); rel=(t-ph[1])/1000
    kind="chain, same Echo" if chain and prev[1]==q[1] else "chain, other Echo" if chain else "thrown by Onslaught" if k==1297794 else f"on its feet, {ph[0]}"
    why[kind]+=1
    hp=c.execute("select payload from event where run_id=? and guid=? and feature='damage' and type='taken' and t between ? and ? and payload like '%\"spell\":1255577,%' order by t limit 1",(run,g[n],T-50,T+600)).fetchone(); h=json.loads(hp[1-1]) if hp else {}
    print(f"{n[-2:]} {(t-eng[i])/1000:6.1f} s {ph[0]}+{rel:4.1f} {sp[n]:6} {q[1][-3:]} {kind}; by {ow[:3]}; hit {(h.get('damage') or 0)/1e3:.0f}k of {(h.get('max_hp') or 0)/1e3:.0f}k, left {(h.get('hp') or 0)/1e3:.0f}k")
print(why.most_common())
