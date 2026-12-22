"""shelters.py LOGDIR: where the players of the seven logs stand while Harsh Winds 1252825 blows (10 s in every 50 s, placed by each run's own ticks and debuffs),
against the server's shelter patches and the 10 yd ring of The Winter Squall: exposed (the debuff is on), or not exposed and inside a patch, the ring, or neither.
World x is the log's y, world y is minus the log's x."""
import sys,glob,pickle,collections as C
P=[(4423.1,-5575.2,6.3,5.2,1),(4402.7,-5531.5,4.1,4.4,2),(4423.1,-5506.5,9.4,9.2,3),(4517.7,-5538.7,11.7,9.0,4),(4499.0,-5533.3,10.4,14.8,4),(4523.4,-5498.2,9.6,9.2,4),(4533.6,-5515.9,7.1,12.1,4),(4456.5,-5457.8,8.3,7.3,5),(4467.9,-5394.1,5.3,4.9,6),(4488.1,-5344.6,3.6,3.5,7),(4539.8,-5375.1,16.9,6.5,8)]
ins=lambda x,y:next((p[4] for p in P if ((x-p[0])/p[2])**2+((y-p[1])/p[3])**2<=1),0)
allm=C.Counter()
for p in sorted(glob.glob(sys.argv[1]+"/[BG]*.pkl")):
    D=pickle.load(open(p,"rb")); s0=D["s0"]; T=lambda e:(e["timestamp"]-s0)/1e3; pl=D["players"]; A=D["actors"]
    on=[(T(e),e["targetID"],e["type"]) for e in D["DebuffsF"] if e["abilityGameID"]==1252825]
    if not on: print(D["name"],"no Harsh Winds debuff: no phase"); continue
    ap=[t for t,_,k in on if k=="applydebuff"]; ex=[]; op={}
    for t,g,k in on:
        if k=="applydebuff": op[g]=t
        elif k=="removedebuff" and g in op: ex.append((op.pop(g),t,g))
    # the begin of the winds modulo 50.0 s: the largest group of applications
    ph=max(ap,key=lambda a:(sum(abs((b-a+25)%50-25)<1 for b in ap),-((a-ap[0])%50))); 
    dead=next((T(e) for e in D["DeathsE"] if (A.get(e["targetID"]) or {}).get("gameID")==250478),0)
    sq=[T(e) for e in D["DamageTakenF"] if e["abilityGameID"]==1309964]; pos=[]
    for e in D["DamageTakenF"]+D["DamageTakenE"]:
        ok=(e.get("resourceActor")==2 and e.get("targetID") in pl and e.get("targetID")) or (e.get("resourceActor")==1 and e.get("sourceID") in pl and e.get("sourceID"))
        if ok and "x" in e: pos.append((T(e),ok,e["y"]/100,-e["x"]/100))
    n=C.Counter(); cell=C.Counter(); seen=set()
    first=min((t for t,g,x,y in pos if x>4350 and -5620<y<-5320),default=0)
    for t,g,x,y in pos:
        if not(first<t<dead) or not(4320<x<4620 and -5620<y<-5270): continue
        q=(t-ph)%50
        if not 1<q<9 or (int(t),g) in seen: continue
        seen.add((int(t),g)); e=any(a-.3<=t<=b+.3 for a,b,h in ex if h==g); i=ins(x,y); ring=bool(sq) and sq[0]-1<=t<=dead and ((x-4519)**2+(y+5300)**2)**.5<25
        k=("exposed" if e else "not exposed")+(", patch" if i else ", ring" if ring else ", neither"); n[k]+=1; allm[k]+=1
        if k in("not exposed, neither","exposed, patch"): cell[k[:4],round(x/5)*5,round(y/5)*5]+=1
    print(D["name"],"phase %.1f, Squall dies %.0f"%(ph%50,dead),dict(n),cell.most_common(9),"applied at",[round(a-ph,1) for a in ap][:16])
print("player-seconds in all",dict(allm))
