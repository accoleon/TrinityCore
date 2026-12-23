import sys; sys.path.insert(0,"/home/accoleon/wowmidnight/stacks/active/i1903pg/tree/docs/evidence/i1903ny/readers")
from logs import *
import collections, statistics as st, bisect, sqlite3, json
# window name by seconds from the first Maul of its cycle; casts give the bounds
def windows(casts,end):
    """casts: sorted (t,name). Yields (phase,a,b)."""
    out=[("opening",0,casts[0][0])]
    for i,(t,n) in enumerate(casts):
        nx=casts[i+1][0] if i+1<len(casts) else end
        if n=="Maul": out+=[("Maul cast",t,min(t+4,nx)),("after Maul",min(t+4,nx),nx)]
        if n=="Onslaught": out+=[("Onslaught cast",t,min(t+7,nx)),("Onslaught hits",min(t+7,nx),nx)]
        if n=="Slam": out+=[("Slam cast",t,min(t+5,nx)),("after Slam",min(t+5,nx),nx)]
        if n=="Fury": out+=[("Fury",t,nx)]
    return [(p,a,min(b,end)) for p,a,b in out if min(b,end)>a]
N={1242860:"Maul",1297792:"Onslaught",1297797:"Slam",1243011:"Fury"}
L=collections.defaultdict(list); TOT=[]; REF={}
for r,k,f in runs({r for r,k in RUNS.items() if k>=22}):
    ac,_=f.master(); ids={i for i,a in ac.items() if a.get("gameID")==246404}
    for p in pulls(f,"Nalorakk"):
        lo,hi=p["fight_start_s"],p["fight_end_s"]
        casts=sorted((f.fs(e['timestamp'])-lo,N[e['abilityGameID']]) for e in f.events("Casts","Enemies",lo-1,hi) if e.get("sourceID") in ids and e["abilityGameID"] in N and (e["type"]=="begincast" or e["abilityGameID"]==1243011))
        hp=sorted((x[0]-lo,x[4]) for kk,v in f.positions().items() if kk.split('.')[0] in map(str,ids) for x in v if lo<=x[0]<=hi)
        mx=max(x[5] for kk,v in f.positions().items() if kk.split('.')[0] in map(str,ids) for x in v if lo<=x[0]<=hi)
        T=[x[0] for x in hp]
        def at(t):
            if t<=T[0]: return mx
            j=bisect.bisect(T,t)
            if j>=len(T): return mx*0.01 if t>=hi-lo-0.5 else hp[-1][1]
            (a,x),(b,y)=hp[j-1],hp[j]; return x+(y-x)*(t-a)/(b-a) if b>a else x
        acc=collections.defaultdict(lambda:[0,0])
        for ph,a,b in windows(casts,hi-lo): acc[ph][0]+=at(a)-at(b); acc[ph][1]+=b-a
        for ph,(d,s) in acc.items(): (L[ph].append(d/s/1e6), REF.__setitem__(ph,d/s/1e6) if r==26968381 else None)
        TOT.append(0.99*mx/(hi-lo)/1e6)
db=sqlite3.connect("file:/home/accoleon/.claude-personal/jobs/25936b7b/tmp/no.sqlite?mode=ro&immutable=1",uri=True)
O={}
for e,g0,lab in ((17,95,'aa'),(15,100,'ab'),(18,110,'ad')):
    a0,a1=db.execute("select opened_ms,ended_ms from encounter where id=?",(e,)).fetchone()
    # casts are on the boss's fixed cycle
    dur=(a1-a0)/1000; casts=[]
    for c in range(5):
        for off,n in((5,"Maul"),(13,"Onslaught"),(23,"Slam"),(30,"Maul"),(38,"Onslaught"),(48,"Slam"),(54,"Fury")):
            if c*65+off<dur: casts.append((c*65+off,n))
    D=[];
    for t,p in db.execute("select t,payload from event where run_id=3 and guid between ? and ? and t between ? and ? and subsystem='Combat' and feature='damage' and type in('done','white','pet_white') order by t",(g0,g0+4,a0,a1)):
        d=json.loads(p)
        if d.get('target_entry')==246404 : D.append(((t-a0)/1000,d.get('damage',d.get('amount',0)) or 0))
    if lab=='aa': print(p[:400]); print(sum(x for _,x in D)/1e6)
    acc=collections.defaultdict(lambda:[0,0])
    for ph,a,b in windows(casts,dur): acc[ph][0]+=sum(x for t,x in D if a<=t<b); acc[ph][1]+=b-a
    O[lab]=(acc,dur)
print("logs' M/s to him, whole fight: median %.2f"%st.median(TOT),[round(x,2) for x in TOT])
print("seconds = the phase's length * (1 - our rate / theirs), for the pulls", *O)
for ph in ("opening","Maul cast","after Maul","Onslaught cast","Onslaught hits","Slam cast","after Slam","Fury"):
    v=sorted(L[ph]); m=st.median(v); r=REF[ph]
    sec=lambda b: " ".join(f"{(1-a[ph][0]/a[ph][1]/1e6/b)*a[ph][1]:+6.1f}" for a,_ in O.values())
    print(f"{ph:15} logs M/s min {v[0]:.2f} median {m:.2f} max {v[-1]:.2f} reference {r:.2f} | ours", " ".join(f"{a[ph][0]/a[ph][1]/1e6:.2f}" for a,_ in O.values()), "| seconds lost against the median", sec(m), "| against the reference", sec(r))
