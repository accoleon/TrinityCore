"""Seconds 0..HI per party: check.py HI NAME=DB [NAME=DB ...]; the log beside each set's copies (median, lowest-highest)."""
import sys,json,importlib.util,sqlite3,statistics as st
from collections import defaultdict
from importlib.machinery import SourceFileLoader
from pathlib import Path
T="/home/accoleon/wowmidnight/tools/mplus-compare/"; sys.path.insert(0,T)
l=SourceFileLoader("mc",T+"mplus-compare"); m=importlib.util.module_from_spec(importlib.util.spec_from_loader("mc",l)); sys.modules["mc"]=m; l.exec_module(m)
HI=float(sys.argv[1]); SETS=[a.split("=",1) for a in sys.argv[2:]]
TANKHEAL={250,268,104,66,73,581,65,264,105,256,257,270,1468}
N={241808:'Matriarch',241813:'Gatherer',241814:'Tender',241816:'Striker',241809:'Yearling',245855:'Spirit',245567:'Effigy'}
PAIRS=[(241808,241813),(241808,241814),(241808,241816),(241813,241814),(241813,241816),(241814,241816)]
def measure(hits,sel):
    """hits [(t,entry,unit,amount)], sel {member: [(t,entry,unit)]} of the dealers"""
    sp=defaultdict(list); out={}
    for t,e,u,_ in hits: sp[(e,u)].append(t)
    by=defaultdict(list)
    for (e,u),v in sp.items():
        if len(v)>3: by[e].append((min(v),max(v)))
    for a,b in PAIRS:
        n=k=0
        for rows in sel.values():
            for t,e,_ in rows:
                if e in(a,b) and all(any(x<=t<=y for x,y in by[z]) for z in(a,b)): n+=1;k+=e==a
        out[f"{N[a]} over {N[b]} %"]=100*k/n if n>=20 else None
    for e in N:
        # the first gather's creatures alone
        v=[b-a for a,b in by[e] if b<HI-3]; out[f"life {N[e]} s"]=st.median(v) if v else None
    ch=back=mins=0
    for rows in sel.values():
        rows=sorted(rows)
        for i in range(1,len(rows)):
            gap=rows[i][0]-rows[i-1][0]
            if gap<8:
                mins+=gap/60
                if rows[i][2]!=rows[i-1][2]:
                    ch+=1
                    back+=any(r[2]==rows[i][2] for r in rows[max(0,i-12):i-1] if rows[i][0]-r[0]<10)
    out["target changes /min"]=ch/mins if mins else None; out["of them back within 10 s"]=back/mins if mins else None
    for s in range(0,int(HI),30): out[f"party damage {s}-{min(int(HI),s+30)} s, M"]=sum(a for t,_,_,a in hits if s<=t<s+30)/1e6
    out["party damage all, M"]=sum(a for _,_,_,a in hits)/1e6
    return out
def log(run):
    ref=m.resolve_ref(run,m.WclCache(Path("/home/accoleon/wowmidnight-runtime/cache/warcraftlogs"))); pl=ref.players(); r=m.align.ref_side(ref,0,HI); act,_=ref.master()
    dd={a for a,p in pl.items() if p['role'] not in('tank','healer')}
    sel={a:[(h[0],h[4],h[5]) for h in r['hits'] if h[1]==a and h[2]==0 and h[4] in N] for a in dd}
    casts=m.ref_player_casts(ref,0,HI,250)
    for a in dd:
        if len(sel[a])<10: sel[a]=[(t,act[g].get('gameID'),f"{g}.{e.get('targetInstance',0)}") for t,_,g,e in casts[a] if g in act and act[g].get('gameID') in N]
    out=measure([(h[0],h[4],h[5],h[3]) for h in r['hits']],sel); out["deaths"]=sum(1 for e in ref.events("Deaths","Friendlies",check=False) if e["type"]=="death" and e.get("targetID") in pl and ref.fs(e["timestamp"])<=HI)
    return out
def ours(db):
    q=sqlite3.connect(f"file:{db}?mode=ro",uri=True); U={i:(e,l) for i,e,l in q.execute("select id,entry,low from unit")}
    out=defaultdict(list)
    for k,inst,route,s in q.execute("select id,instance_id,route,started_ms from keystone_run order by id").fetchall():
        mem=q.execute("select guid,spec from keystone_member where keystone_run=?",(k,)).fetchall(); w=(s,s+HI*1000)
        hits=[((t-s)/1000,U[u][0],u,(a or 0)+(b or 0)) for t,u,a,b in q.execute("select t,target,amount,absorbed from damage_done where instance_id=? and t between ? and ?",(inst,*w)) if u in U and U[u][0]]
        sel={}
        for g,spec in mem:
            if spec in TANKHEAL: continue
            sel[g]=[((t-s)/1000,U[u][0],u) for t,u in q.execute("select t,target from damage_white where guid=? and t between ? and ?",(g,*w)) if u in U and U[u][0] in N]
            if len(sel[g])<10:
                rows=[(t,json.loads(p)) for t,p in q.execute("select t,payload from event_row where guid=? and feature='rotation' and type in('cast_verified','cast_unverified') and t between ? and ?",(g,*w))]
                sel[g]=[((t-(d.get('read_ms') or 0)-s)/1000,d.get('target_entry'),d.get('target_guid') or d.get('target_entry')) for t,d in rows if d.get('target_entry') in N]
        r=measure(hits,sel); g=[x for x,_ in mem]
        dead=sorted(t for t, in q.execute(f"select t from damage_taken where killed=1 and guid in({','.join(map(str,g))}) and t between ? and ?",w))
        r["deaths"]=len(dead); out[route].append(r)
    return out
RUN={"blood":"26968381"}
data=[(n,ours(d)) for n,d in SETS]
f=lambda x:"-" if x is None else f"{x:.0f}" if abs(x)>=20 else f"{x:.1f}"
def cell(v):
    v=[x for x in v if x is not None]
    return "-" if not v else f(st.median(v))+(f" ({f(min(v))}-{f(max(v))})" if len(v)>1 else "")
for route in sorted(data[0][1]):
    ref=log(RUN.get(route,route.removeprefix("log-")))
    print(f"\n### {route}\n| | log | "+" | ".join(f"{n} ({len(d[route])})" for n,d in data)+" |\n|---|---|"+"---|"*len(data))
    for key in ref:
        cells=[cell([r[key] for r in d[route]]) for _,d in data]
        if ref[key] is None and all(c=="-" for c in cells): continue
        print(f"| {key} | {f(ref[key])} | "+" | ".join(cells)+" |")
