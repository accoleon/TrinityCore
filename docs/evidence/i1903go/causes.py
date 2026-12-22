"""causes.py: The Hoardmonger's stretch (route pull 12 dead -> boss pulled) of each party, each second to one cause."""
import sys,json,collections,bisect,pickle,sqlite3
sys.path.insert(0,"/tmp/i1903go/gi")
import state as S
DB="/home/accoleon/wowmidnight-runtime/evidence/i1903ea/party-run-1.sqlite"
SPOT={11000478:"Berry Bush 478",11000480:"Berry Bush 480",11000458:"Salmon 458",11000498:"Salmon 498",11000453:"Apples 453",11000479:"Apples 479",11000469:"Apples 469",11000492:"Apples 492"}
def who(q,F):
    e={q.cr[u]["entry"] for u in F}; s={q.cr[u]["spawn"] for u in F}; r={S.OF.get(x) for x in s}
    if 11000593 in s: return "Spirit of Hunger 11000593 (left out)"+(" + carried" if r&{13,14} else "")
    if r&{13,14} or 11000591 in s: return "carried packs 13/14 away from the boss"
    if 245752 in e: return "Keen-Eyed Striker of the bush"
    if r&set(range(1,13)): return "route pull creature left alive"
    if e<=S.SUMMONS: return "summons"
    return "other creature "+",".join(str(x) for x in sorted(e)[:2])
def run(db=DB,rid=50,pk="/tmp/gi/run1.pkl"):
    c=sqlite3.connect(f"file:{db}?mode=ro",uri=True); out={}
    for n,q in S.parties(pk).items():
        p=q.p
        if not p["boss"]: continue
        a=max([q.killed.get(x,0) for x in S.ROUTE[12]]+[0]); 
        ev=[]
        for t,g,ty,f,js in c.execute("select t,guid,type,feature,payload from event where run_id=? and guid in (%s) and feature in ('gate','pull') and type in ('pick','use','done','prepull','walk_plan','carry','healer_hold') and t between ? and ? order by t,id"%",".join(map(str,p["members"])),(rid,p["t0"],p["t0"]+p["boss"]*1000+2000)):
            ev.append(((t-p["t0"])/1000,g,ty,json.loads(js)))
        out[n]=(q,a,p["boss"],ev)
    return out
def moving(q,t):
    r=q.p["pos"][q.p["tank"]]; i=bisect.bisect_left(r,(t-1.0,)); j=bisect.bisect_left(r,(t+1.0,))
    s=r[max(0,i-1):j+1]
    if len(s)<2: return False
    return ((s[-1][1]-s[0][1])**2+(s[-1][2]-s[0][2])**2)**.5/max(.5,s[-1][0]-s[0][0])>2.0
def classify(q,a,b,ev):
    C=collections.OrderedDict(); rows=[]
    hold=[];o=None;gw=[];w=None
    for t,g,ty,d in ev:
        if ty=="healer_hold":
            if d["result"]=="held": o=t
            elif o is not None: hold.append((o,t)); o=None
        if ty=="walk_plan":
            if d["result"]=="planned" and d.get("gather"): w=t
            elif w is not None and d["result"]!="planned": gw.append((w,t)); w=None
    picks=[(t,d["spawn"],d["use_entry"]) for t,g,ty,d in ev if ty=="pick"]
    uses=[(t,g,d) for t,g,ty,d in ev if ty=="use" and d["result"]=="used"]
    lasturn=max([t for t,g,d in uses if d["use_entry"]==245821] or [0]); done=[t for t,g,ty,d in ev if ty=="done"]; done=done[0] if done else b
    for t in range(int(a),int(b)):
        F=q.fighting(t); dead=any(x<=t<y for x,y,g in q.dead)
        if any(x<=t<y for x,y in q.rec) or dead: k="deaths: "+("fight on" if F else "revival, run back, buffs")
        elif F: k="fight: "+who(q,F)
        elif any(x<=t<y for x,y in hold): k="hold: healer mana"
        elif t>=done: k="ready walk and countdown"
        elif t>=lasturn: k="last urn to the boss awake"
        elif any(x<=t<y for x,y in gw): k="walk: gather of carried packs"
        else:
            pk=[x for x in picks if x[0]<=t+.5]; pk=pk[-1] if pk else None
            tgt="?" if not pk else "an urn" if pk[2]==245821 else SPOT.get(pk[1],str(pk[1]))
            nx=[u for u in uses if u[0]>=t-3]
            if moving(q,t): k="walk: to "+tgt
            elif any(-3<=t-u[0]<=3 for u in uses): k="use cast"
            else: k="stands, no order seen"
        rows.append((t,k)); C[k]=C.get(k,0)+1
    return C,rows
if __name__=="__main__":
    O=run(); A=collections.OrderedDict()
    for n in O:
        C,rows=classify(*O[n]); A[n]=C
    keys=sorted({k for C in A.values() for k in C},key=lambda k:-sum(C.get(k,0) for C in A.values()))
    print("cause | "+" | ".join(A)+" | +20 mean | +24 mean"); 
    f=lambda ns,k: sum(A[n].get(k,0) for n in ns)/len(ns)
    n20=[n for n in A if n[0]=="t"]; n24=[n for n in A if n[0]=="u"]
    for k in keys: print(k,"|"," | ".join(str(A[n].get(k,0)) for n in A),f"| {f(n20,k):.0f} | {f(n24,k):.0f}")
    print("total |"," | ".join(str(sum(A[n].values())) for n in A),f"| {sum(f(n20,k) for k in keys):.0f} | {sum(f(n24,k) for k in keys):.0f}")
    if len(sys.argv)>1:
        O_=classify(*O[sys.argv[1]])[1]; last=None
        for t,k in O_:
            if k!=last: print(t,k); last=k
