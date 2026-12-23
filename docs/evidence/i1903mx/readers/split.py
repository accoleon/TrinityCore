"""split.py PICKLES REF.json: Blood, per stretch and per ability: damage k a second, hits a minute, mean hit; casts a minute. ref | median party of +20 | bb (+24)."""
import sys,json,collections as C,statistics as st,sqlite3
R="/home/accoleon/wowmidnight/stacks/active/i1903lp/tree/docs/evidence/i1903mj/readers"; sys.path.insert(0,R); sys.dont_write_bytecode=True
import mj,keys
RF=json.load(open(sys.argv[2])); L=list(mj.load(sys.argv[1]))
tb={241812:"The Hoardmonger",244100:"Sentinel of Winter",246404:"Nalorakk"}
rk={b:(min(x[0] for x in RF["done"] if x[2]==e),max(x[0] for x in RF["done"] if x[2]==e)) for e,b in tb.items()}
rm=keys.marks(rk,0); rf=keys.spans([x[0] for x in RF["done"]]+[x[0] for x in RF["taken"] if x[2]])
def tab(m,F,end,done,casts):
    def seg(t):
        for i in range(6):
            if m[i] is not None and m[i]<=t and (m[i+1] is None or t<m[i+1]): return "trash" if i%2==0 else keys.STR[i]
    sec=C.Counter(); D=C.defaultdict(lambda:[0,0]); K=C.Counter()
    for a,b in F:
        for k in range(int(a*2),int(b*2)+1):
            if k/2<=end and (s:=seg(k/2)): sec[s]+=.5
    for t,sp,v in done:
        if t<=end and (s:=seg(t)): D[s,sp][0]+=v; D[s,sp][1]+=1
    for t,sp in casts:
        if t<=end and (s:=seg(t)): K[s,sp]+=1
    return sec,D,K
T={"ref":tab(rm,rf,1e9,[(x[0],1 if x[4]==1 else x[4],x[5]) for x in RF["done"] if x[1]=="Blood"],[(x[0],x[2]) for x in RF["casts"] if x[1]=="Blood"])}
for P in L:
    o=keys.build(P); g=next(k for k,v in P["mem"].items() if v=="Blood")
    ev=[e for e in P["ev"] if e[1]==g]
    d=[(e[0],e[4]["spell"] or 1,e[4]["amount"]) for e in ev if e[2]=="damage" and e[3]=="done" and e[4].get("target_entry")]
    k=[(e[0],e[4]["spell"]) for e in ev if e[2]=="rotation" and e[3] in("cast_verified","cast_unverified")]
    T[P["s"]]=tab(keys.marks(o["kill"],o["end"]),o["fights"],o["end"],d,k)
names=json.load(open("names.json")) if len(sys.argv)>3 else {}
for s in ("The Hoardmonger","Sentinel of Winter","Nalorakk","trash"):
    s=s if s=="trash" else {"The Hoardmonger":"Hoardmonger","Sentinel of Winter":"Sentinel"}.get(s,s)
    who=[k for k in T if T[k][0][s]>30]; print("\n==",s,{k:T[k][0][s] for k in who})
    sp=sorted({x[1] for k in who for x in list(T[k][1])+list(T[k][2]) if x[0]==s},key=lambda q:-max(T[k][1][s,q][0]/T[k][0][s] for k in who))
    print("spell | "+" | ".join(who)+"   (k/s, hits/min x k per hit, casts/min)")
    for q in sp:
        def c(k):
            sec,D,K=T[k]; v,n=D[s,q]; return f"{v/sec[s]/1e3:6.1f} {n*60/sec[s]:5.1f}x{v/max(n,1)/1e3:5.0f} c{K[s,q]*60/sec[s]:4.1f}"
        if max(T[k][1][s,q][0]/T[k][0][s]/1e3 for k in who)>.4 or max(T[k][2][s,q]*60/T[k][0][s] for k in who)>.25: print(f"{q:8} {names.get(str(q),'')[:24]:24}| "+" | ".join(c(k) for k in who))
