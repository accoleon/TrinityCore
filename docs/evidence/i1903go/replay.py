"""replay.py: seconds of the stretch under the branch's rules, per recorded party (run 1).
A model of the stretch (straight walks at a fitted speed + fights, holds and uses of fitted length) is fitted on six parties
(ta tb tc ua ub uc) and judged on the other six by the recorded order of the puller's stops. The same model then gets the stops the new
rules choose. Costs the model leaves out (deaths, creatures left alive or met on the way, stands) are kept as recorded in the slow bound and
dropped in the fast one."""
import sys,json,math,statistics as st,collections
sys.argv=[sys.argv[0]]
import causes as K, tl
FIT="ta tb tc ua ub uc".split()
SP={11000478:(4297.0,-4982.3),11000480:(4166.2,-4972.0),11000453:(4309.0,-5178.6),11000469:(4115.5,-5127.0),11000492:(4124.0,-5115.1),11000458:(4219.1,-5087.8),11000498:(4248.1,-5169.5)}
O=K.run(); D={}
for n,(q,a,b,ev) in O.items():
    C,rows=K.classify(q,a,b,ev); tank=q.p["tank"]
    for t,g,ty,d in ev:
        if ty=="use" and d["result"]=="used" and d["spawn"] not in SP:
            r=q.p["pos"][g]; i=K.bisect.bisect_left(r,(t,)); i=min(i,len(r)-1); SP.setdefault(d["spawn"],(r[i][1],r[i][2]))
    r=q.p["pos"][tank]; i=min(K.bisect.bisect_left(r,(a,)),len(r)-1)
    uses=[(t,g,d["spawn"],d["use_entry"]==245821,bool(d["errand"])) for t,g,ty,d in ev if ty=="use" and d["result"]=="used"]
    f=lambda *w: sum(v for k,v in C.items() if any(x in k for x in w))
    D[n]=dict(lv=n[0],total=sum(C.values()),start=r[i][1:3],uses=uses,a=a,b=b,walk=f("walk: to"),bush=f("Striker"),spirit=f("11000593"),pack=f("carried packs 13/14 away"),
      mana=f("healer mana"),last=f("last urn","ready walk"),cast=f("use cast"),other=f("deaths","left alive","other creature","stands","summons"),gather=f("gather of carried"))
dist=lambda p,q: math.dist(p,q)
def stops(d): return [SP[s] for t,g,s,u,e in d["uses"] if not e and t>d["a"]]
def length(p,pts):
    L=0
    for q in pts: L+=dist(p,q); p=q
    return L
fit=[D[n] for n in FIT]
v=sum(length(d["start"],stops(d)) for d in fit)/sum(d["walk"] for d in fit)
med=lambda k,lv: st.median(d[k] for d in fit if d["lv"]==lv)
par={lv:{k:med(k,lv) for k in ("bush","spirit","pack","mana","last","cast")} for lv in "tu"}
print(f"fitted walk speed {v:.1f} yd/s; fitted seconds +20 {par['t']} +24 {par['u']}")
def old(d):
    p=par[d["lv"]]; return length(d["start"],stops(d))/v+sum(p.values())
print("\nthe model on the recorded stops, without deaths, other creatures and stands: party, recorded, model, difference")
err=[]
for n,d in D.items():
    r=d["total"]-d["other"]; m=old(d); err.append((n,m-r)); print(n,"fit  " if n in FIT else "judge",r,round(m),f"{m-r:+.0f}")
j=[abs(e) for n,e in err if n not in FIT]; print("judging parties: mean absolute difference",round(st.mean(j)),"s, largest",round(max(j)))
URN=[SP[s] for s in SP if 12190010<=s<=12190015]; c=(sum(x for x,y in URN)/len(URN),sum(y for x,y in URN)/len(URN))
def new(d,bush_first,fails):
    """bush_first: the Berry Bush was used at the start (the seventeenth round). fails: the carried pack is fought in front of the boss."""
    p=par[d["lv"]]; done={s for t,g,s,u,e in d["uses"] if t<=d["a"]}
    pts=[]; t=0
    free=[s for s in (11000469,11000492) if s not in done]
    if free: pts.append(SP[free[0]]); t+=3
    if 11000458 not in done: t+=0 if free else 8         # a member's errand
    fights=[11000498]+([] if bush_first else [11000478]); here=pts[-1] if pts else d["start"]
    order=min(([SP[x] for x in o] for o in (fights,fights[::-1])),key=lambda o:length(here,o)); pts+=order
    t+=length(d["start"],pts)/v+p["spirit"]+(0 if bush_first else p["bush"])+p["mana"]+3
    # then the puller walks to the pack and the members' uses run beside it: a dealer to the barrel, back to the last urn
    draw=dist(pts[-1],SP[11000453])/v+12
    members=draw+3+min(dist(SP[11000453],u) for u in URN)/7+2+2
    return t+members+p["last"]+(p["pack"] if fails else 0)
print("\nrecorded seconds and the new rules: party | recorded | bush at the start: fast - slow | bush late: fast - slow")
print("fast: the carried pack goes into the boss and nothing else happens; slow: the pack is fought in front of the boss and the party's recorded deaths, other fights and stands stay")
S=collections.defaultdict(list)
for n,d in D.items():
    row=[]
    for bf in (True,False):
        lo=new(d,bf,False); hi=new(d,bf,True)+d["other"]; row+=[lo,hi]
        S[(bf,n in FIT)].append((d["total"]-hi,d["total"]-lo,d["lv"]))
    print(n,"fit  " if n in FIT else "judge","|",d["total"],"|",f"{row[0]:.0f} - {row[1]:.0f} (saves {d['total']-row[1]:.0f} to {d['total']-row[0]:.0f})","|",f"{row[2]:.0f} - {row[3]:.0f} (saves {d['total']-row[3]:.0f} to {d['total']-row[2]:.0f})")
for (bf,isfit),x in S.items():
    lo=[a for a,b,_ in x]; hi=[b for a,b,_ in x]
    print("bush at the start" if bf else "bush late","| fit" if isfit else "| judge",f"| saved, slow bound: {min(lo):.0f} to {max(lo):.0f}, median {st.median(lo):.0f} | fast bound: {min(hi):.0f} to {max(hi):.0f}, median {st.median(hi):.0f}")
