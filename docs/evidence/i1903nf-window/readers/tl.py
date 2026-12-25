import importlib.machinery, importlib.util, sys, json, statistics as st
from collections import defaultdict
sys.path.insert(0,"/home/accoleon/wowmidnight/tools/mplus-compare")
sys.argv[0]="/home/accoleon/wowmidnight/tools/mplus-compare/mplus-compare"
l=importlib.machinery.SourceFileLoader("mpc",sys.argv[0]); s=importlib.util.spec_from_loader("mpc",l)
m=importlib.util.module_from_spec(s); sys.modules["mpc"]=m; l.exec_module(m)
cache=None
import inspect
src=open(sys.argv[0]).read()
ROG=261
SP={185313:"DANCE",121471:"BLADES",280719:"SecTec",319175:"BP",197835:"Storm",426591:"Goremaw",196819:"Evis",185438:"SStrike",1752:"SinS",53:"Backstab",114014:"Toss",315496:"SnD",1236994:"POTION",1297761:"TRINK",1766:"kick",1966:"Feint",36554:"Step",441776:"CdG",1856:"Vanish",2983:"Sprint",5938:"Shiv",31224:"Cloak",185311:"Vial",5277:"Evasion",2094:"Blind",1833:"Cheap",408:"Kidney"}
BUFFS={185422:"D",185313:"D",121471:"B",1236994:"P",1297761:"T",1309274:"G",32182:"L",80353:"L",2825:"L",390386:"L",264667:"L",10060:"PI",1236616:"LP"}
OUT={}
import sqlite3
for n in ("Cache","ResponseCache","WclCache"):
    if hasattr(m,n): C=getattr(m,n)
def cache():
    import pathlib
    return C(pathlib.Path("/home/accoleon/wowmidnight-runtime/cache/warcraftlogs"))
MAIN={185313,121471,280719,319175,197835,426591,196819,185438,1752,53,114014,315496,441776,2094,5938}
def spans(rows,hi):
    o=[];on=None
    for t,k in rows:
        if k=="off":
            if on is not None:o.append((on,t))
            on=None
        elif on is None:on=t
    if on is not None:o.append((on,hi))
    return o
def ref_tl(rid,lo=0,hi=100):
    ref=m.resolve_ref(rid,cache()); g=m.ref_gathers(ref,8)[0]; st_=g["stand"]
    a=[x for x,p in ref.players().items() if p["spec"]=="Rogue-Subtlety"][0]
    D=[(t-st_,sp,am,cr,tg) for t,sp,am,pet,cr,tg in m.ref_player_damage(ref,0,st_+hi).get(a,[])]
    Cc=[]
    for t,sp,tg,e in m.ref_player_casts(ref,0,st_+hi).get(a,[]):
        cp=en=None
        for r in e.get("classResources") or []:
            if r["type"]==4: cp=r["amount"]
            if r["type"]==3: en=r["amount"]
        Cc.append((t-st_,sp,cp,en,e.get("attackPower")))
    au={}
    for sp,rows in m.ref_auras(ref,0,st_+hi)[a].items(): au[sp]=[(x-st_,y-st_) for x,y in spans([r[:2] for r in rows],st_+hi)]
    return dict(D=D,C=Cc,A=au,stand=st_)
def ours_tl(db,suf,hi=100):
    O=m.Ours(db); P=O.parties(20,{suf})[0]
    c=m.our_gather_chains(P,8)[0]; e=P.chains()[c]; s0=e["stand"] or min([w for w in P.wipes]+[e["begin"]+40000])
    g=[x for x,mm in P.members.items() if mm["spec_id"]==261][0]
    D=[]
    for t,sp,am,ab,fl,tg in O.q("select t,spell,amount,absorbed,flags,target from damage_done d where guid=? and run_id=? and t between ? and ? and target in (select id from unit where entry>0) order by t",g,P.run,P.start,s0+hi*1000):
        D.append(((t-s0)/1000,sp or 0,am,bool(fl&2),tg))
    Cc=[((t-s0)/1000,sp,None,d.get("power_before"),None) for t,sp,src,d in m.dedupe_casts(m.our_casts(P,g,P.start,s0+hi*1000,m.ALL_SOURCES))]
    au={sp:[(x-s0/1000,y-s0/1000) for x,y in spans(r,(s0+hi*1000)/1000)] for sp,r in m.our_auras(P,s0+hi*1000)[g].items()}
    return dict(D=D,C=Cc,A=au,stand=(s0-P.start)/1000,nostand=e["stand"] is None,wipe=[(w-s0)/1000 for w in P.wipes[:1]],dead=[(x-s0)/1000 for x in P.deaths[g][:1]])
FAM={319175:319175,319190:319175,1269565:319175,282449:280719,280720:280719,1269560:280719,197835:197835,1269205:196819,196819:196819,328082:196819,212743:197835}
def show(T,lo,hi):
    D=T["D"];prev=None
    for t,sp,cp,en,ap in T["C"]:
        if not lo<=t<=hi: continue
        if sp not in SP and sp not in (441776,): continue
        b="".join(sorted({n for k,n in BUFFS.items() for x,y in T["A"].get(k,[]) if x-.05<=t<=y}))
        hits=[d for d in D if t-.05<=d[0]<t+1.5 and FAM.get(d[1])==sp]
        line=f"{t:7.2f} {SP.get(sp,sp):8s} cp={cp} en={en} [{b}]"
        by=defaultdict(list)
        for d in hits: by[d[1]].append(d)
        for k,v in by.items(): line+=f"  {k}: {len({d[4] for d in v})}t {sum(d[2] for d in v)/len(v)/1000:.0f}k c{sum(d[3] for d in v)}/{len(v)}"
        print(line)
if __name__=="__main__":
    a=sys.argv[1]; lo,hi=float(sys.argv[2]),float(sys.argv[3])
    T=ref_tl(a) if a.isdigit() else ours_tl("/tmp/nf/"+(sys.argv[4] if len(sys.argv)>4 else "nd.sqlite"),a)
    print("##",a,{k:v for k,v in T.items() if k in("stand","nostand","wipe","dead")}); show(T,lo,hi)
