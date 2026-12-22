"""causes.py DB RUN AURA: why each application past 2.05 s ran on: the first cause that covers most of its wait."""
import sys,sqlite3,json,collections as C
from lib import *
def causes(db,run,aura,lim=2.05):
    L=[a for a in ours(db,run) if a["aura"]==aura]; c=sqlite3.connect(f"file:{db}?mode=ro",uri=True); names=dict(c.execute("select guid,name from bot")); g={n:i for i,n in names.items()}
    disp=[(t,json.loads(p)) for t,p in c.execute("select t,payload from event where run_id=? and feature='dispel' and type='cast' order by t",(run,))]
    od=[(t,json.loads(p)) for t,p in c.execute("select t,payload from event where run_id=? and feature='controller' and type='order' and payload like '%\"kind\":\"dispel\"%' order by t,id",(run,))]
    out=[]
    for a in L:
        if a.get("age",99)<lim: continue
        s=a["party"]; t0=a["t0"]; t1=a["t1"] or t0+16000; W=C.Counter()
        H=[n for n in g if n.endswith(s) and n[:-2] in("Kukokarn","Braev")]
        cd=[(t,t+8000,d["aura"]) for t,d in disp if d["dispeller"] in H and d["result"]=="removed" and d["spell"] in(77130,4987) and t<t1]
        dead=[t for (t,) in c.execute("select t from event where run_id=? and guid=? and feature='death' and type='died' and t<?",(run,g[H[0]],t1))]; up=[t for (t,) in c.execute("select t from event where run_id=? and guid=? and feature='death' and type='revived'",(run,g[H[0]]))]
        ref=[(t,d["reason"]) for t,d in od if d["bot"] in H and d["state"]=="refused" and t0-100<=t<=t1+2000]
        acc=[(t,next((u for u,e in od if e["order_id"]==d["order_id"] and e["state"] not in("issued","accepted")),t1),d["target"],next((e["reason"] for u,e in od if e["order_id"]==d["order_id"] and e["state"] not in("issued","accepted")),"")) for t,d in od if d["bot"] in H and d["state"]=="accepted" and t0-1600<=t<=t1]
        for t in range(int(t0),int(t1),50):
            dd=[x for x in dead if x<=t]
            if dd and not any(dd[-1]<u<=t for u in up): W["healer dead"]+=50; continue
            q=[x for x in cd if x[0]<=t<x[1]]
            if q: W["cooldown after "+("the same aura" if q[-1][2]==aura else str(q[-1][2]))]+=50; continue
            o=[x for x in acc if x[0]<=t<x[1]]
            if o: W["ordered, healer casts something else" if o[-1][2]==a["bearer"]+s or 1 else ""]+=50; continue
            r=[x for x in ref if x[0]<=t<x[0]+4000]
            W["after refused: "+r[-1][1] if r else "no order"]+=50
        out.append((a,W))
    return out
if __name__=="__main__":
    n=C.Counter();m=C.Counter()
    for a,W in causes(sys.argv[1],int(sys.argv[2]),int(sys.argv[3])):
        k=W.most_common(1)[0][0]; n[k]+=1
        for x,y in W.items(): m[x]+=y
        print(a["run"],a["party"],a["level"],a["bearer"],a["age"] if "age" in a else None,a["why"],dict(W))
    print("main cause",dict(n)); print("ms by cause",dict(m))
