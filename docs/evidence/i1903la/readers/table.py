"""table.py LOGDIR OURS.pkl[:LEVEL] [--json OUT]: one row per creature and ability, the seven logs (median, least-most of the runs' medians) beside ours.
u units fought; c/u casts a unit; first s after the unit's first contact; every s between casts of a unit; cast ms; out share of begun casts that end;
hit before mitigation (thousands), direct and periodic; tgt players hit by one event; tank share of hits on the tank; dps thousands before mitigation a unit a second in the fight."""
import sys,glob,pickle,json,collections as C,statistics as S
from common import log
def rows(R):
    U=R["units"]; al=C.Counter(); n=C.Counter()
    for k,(e,a,b,d) in U.items(): n[e]+=1; al[e]+=max(1,(d or b)-a)
    for e in list({h[1][0] for h in R["hits"]}): al[e]=max(1,al[e])
    out={}; beg=C.defaultdict(list); cas=C.defaultdict(list)
    for x in R["begins"]: beg[x[1][0],x[2]].append(x)
    for x in R["casts"]: cas[x[1][0],x[2]].append(x)
    H=C.defaultdict(list)
    for h in R["hits"]: H[h[1][0],h[2],h[9]].append(h)
    for key in set(beg)|set(cas)|{(a,b) for a,b,_ in H}:
        e,s=key; o=out[key]={"u":n[e]}
        src=beg.get(key) or cas.get(key) or []
        if src:
            by=C.defaultdict(list)
            for x in src: by[x[1]].append(x[0])
            o["cu"]=len(src)/max(1,n[e]); o["first"]=S.median(min(v)-U[k][1] for k,v in by.items()); iv=[b-a for v in by.values() for a,b in zip(sorted(v),sorted(v)[1:])]
            if iv: o["every"]=S.median(iv)
            ms=[x[3] for x in cas.get(key,[]) if x[3]] or [x[3] for x in src if x[3]]
            if ms: o["cast"]=S.median(ms)
            if beg.get(key): o["out"]=len(cas.get(key,[]))/len(beg[key])
            o["cpm"]=60*len(src)/al[e]
        for per,p in ((False,""),(True,"p")):
            h=[x for x in H.get((e,s,per),[]) if x[5]>0]
            if not h: continue
            o[p+"hit"]=S.median(x[5] for x in h)/1e3; o[p+"n"]=len(h); o[p+"tank"]=sum(x[4]=="tank" for x in h)/len(h); o[p+"hpm"]=60*len(h)/al[e]
            if not per and s!=1:
                g=[];h.sort()
                for x in h:
                    if g and g[-1][1]==x[1] and x[0]-g[-1][0]<.35: g[-1][2]+=1
                    else: g.append([x[0],x[1],1])
                o["tgt"]=sum(x[2] for x in g)/len(g)
        o["dps"]=sum(x[5] for q in (False,True) for x in H.get((e,s,q),[]))/1e3/al[e]; o["min"]=al[e]/60
    return out
def fold(L,key,f):
    v=[r[key][f] for r in L if key in r and f in r[key]]
    return (S.median(v),min(v),max(v),len(v)) if v else None
F=[("cu","c/u",1),("first","first",1),("every","every",1),("cast","cast",0),("out","out",2),("hit","hit",0),("n","n",0),("tgt","tgt",1),("tank","tank",2),("phit","tick",0),("pn","n",0),("phpm","ticks/m",1),("ptank","tank",2),("dps","dps",1)]
if __name__=="__main__":
    L=[log(p) for p in sorted(glob.glob(sys.argv[1]+"/[BG]*.pkl"))]; names={}; ab={}
    for r in L: names.update(r["names"]); ab.update(r["abil"])
    p,_,lv=sys.argv[2].partition(":"); O=[r for r in pickle.load(open(p,"rb")) if not lv or r["level"]==int(lv)]
    RL=[rows(r) for r in L]; RO=[rows(r) for r in O]; keys=set().union(*RL,*RO); mins=lambda k:fold(RL,k,"min")
    print("logs:",", ".join(r["name"] for r in L),"| ours:",len(O),"parties")
    for e in sorted({k[0] for k in keys if k[0]},key=lambda e:-(sum((fold(RL,k,"dps") or [0])[0]*(mins(k) or [0])[0] for k in keys if k[0]==e))):
        m=max((mins(k) or (0,))[0] for k in keys if k[0]==e); print(f"\n## {e} {names.get(e,'?')}: {m:.1f} unit-minutes a log run")
        for k in sorted((k for k in keys if k[0]==e),key=lambda k:-(fold(RL,k,"dps") or [0])[0]):
            a=[];
            for f,n,d in F:
                x,y=fold(RL,k,f),fold(RO,k,f)
                if f in("n","pn"): continue
                if x or y: a.append(f"{n} "+(f"{x[0]:.{d}f} ({x[1]:.{d}f}-{x[2]:.{d}f})" if x else "-")+" / "+(f"{y[0]:.{d}f}" if y else "-"))
            print(f"{k[1]} {'melee' if k[1]==1 else ab.get(k[1],'?')} [{sum(k in r for r in RL)} logs, {sum(k in r for r in RO)} ours] "+" | ".join(a))
