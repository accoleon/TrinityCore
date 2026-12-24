import os,collections,statistics as st
src=open(os.environ["CLAUDE_JOB_DIR"]+"/tmp/foc2.py").read().split("def show")[0]; exec(src)
A=collections.defaultdict(list); rows=[]
for rid in ("26968381","26976463","27177711","27217303"):
    r=m.resolve_ref(rid,m.WclCache(m.runtime_root()/"cache"/"warcraftlogs")); p=r.players(); ow=r.owner(); ac,_=r.master(); D=[]; first={}
    for e in m.ref_damage_events(r,0,None):
        s=e.get("sourceID"); s=s if s in p else ow.get(s)
        if e["type"]!="damage" or s not in p or e.get("targetID") in p: continue
        t=r.fs(e["timestamp"])
        if t<300: D.append((t,s,(e["targetID"],e.get("targetInstance",0)),e.get("amount",0)+e.get("absorbed",0)))
    n=lambda u: ac.get(u[0],{}).get("name")
    h=min(d[0] for d in D if n(d[2])=="Spirit of Hunger" and d[0]>90)
    rows.append((rid,sum(d[3] for d in D if h<=d[0]<h+30)/3e7,sum(d[3] for d in D if h<=d[0]<h+60)/6e7,max(sum(d[3] for d in D if h+a<=d[0]<h+a+10)/1e7 for a in range(-10,30))))
    by=collections.defaultdict(collections.Counter)
    for t,s,u,x in D:
        if h+10<=t<h+50: by[p[s]["spec"][:4]][n(u)]+=x; by["ALL"][n(u)]+=x
    for s,k in by.items():
        T=sum(k.values()); A[s].append((T/4e7,)+tuple(k[q]/T for q in("Spirit of Hunger","Starvation Effigy","Earthwhisper Tender","Curious Yearling","Territorial Matriarch")))
print("logs: id, first 30 s, first 60 s, peak10",*[(a,round(b,2),round(c,2),round(d,2)) for a,b,c,d in rows])
for n,v in sorted(A.items()): print("  ",n,len(v)," ".join(f"{st.mean(x[k] for x in v):.2f}" for k in range(6)))
