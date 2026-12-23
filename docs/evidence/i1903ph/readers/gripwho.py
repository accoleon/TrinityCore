"""gripwho.py RUN...: whom the retail Blood tank grips: every Death Grip, Dark Command, Gorefiend's Grasp on the creature with its first damage before or after the cast, yards from the tank's place to the creature's nearest sample, whether the creature hit a member other than the tank in the 3 s before, and whether it casts."""
import sys,os,collections as C,math,bisect
KS=sys.argv[1:]; E="/home/accoleon/wowmidnight-runtime/evidence/i1903-tempo/readers/extract.py"
src=open(E).read().split("\ndef ours(")[0]; __file__=E; sys.argv=["x"]; exec(src)
from pathlib import Path
m=mod(); T=C.Counter()
for rid in KS:
    r=m.resolve_ref(rid,m.WclCache(Path("/home/accoleon/wowmidnight-runtime/cache/warcraftlogs"))); rec=r.record; off=-(rec["clock"]["fight_start_minus_run_start_s"]); A,AB=r.master(); pl=r.players(); tank=next(i for i,p in pl.items() if p["role"]=="tank"); pos=r.positions()
    f=lambda e:r.fs(e["timestamp"])-off; key=lambda i,n:f"{i}.{n or 0}"; first={}; hits=C.defaultdict(list); tk=[(x[0]-off,x[1],x[2]) for x in pos.get(f"{tank}.0",[])]
    for e in r.events("DamageDone",check=False):
        if e["type"]=="damage": k=key(e.get("targetID"),e.get("targetInstance")); first[k]=min(first.get(k,9e9),f(e))
    for e in r.events("DamageTaken",check=False):
        if e["type"]=="damage" and e.get("targetID") in pl: k=key(e.get("sourceID"),e.get("sourceInstance")); first[k]=min(first.get(k,9e9),f(e)); hits[k].append((f(e),e["targetID"]))
    def near(v,t):
        i=bisect.bisect_left(v,(t,)); c=[v[j] for j in (i-1,i) if 0<=j<len(v)]; return min(c,key=lambda p:abs(p[0]-t)) if c else None
    for e in r.events("Casts",check=False):
        n=AB.get(e.get("abilityGameID"),"")
        if e["type"]!="cast" or e.get("sourceID")!=tank or n not in("Death Grip","Dark Command"): continue
        t=f(e); k=key(e.get("targetID"),e.get("targetInstance")); a=A.get(e.get("targetID")) or {}; c=near([(x[0]-off,x[1],x[2]) for x in pos.get(k,[])],t); p=near(tk,t); d=math.hypot(c[1]-p[1],c[2]-p[2]) if c and p and abs(c[0]-t)<3 else -1
        fr=t-first.get(k,9e9); off_=[h for h in hits[k] if t-4<h[0]<=t]; loose=bool(off_) and off_[-1][1]!=tank
        w="opens it (no damage before)" if fr<-0.1 or fr<.3 else "loose, on a member" if loose else "fresh (hit < 4 s ago)" if fr<4 else "fighting"
        T[n,w]+=1; print(rid,f"{t:.0f} {n} {a.get('name')} first hit {-fr:+.1f} s, {d:.0f} yd, {w}")
for k,v in sorted(T.items()): print(k,v/len(KS),"a key")
