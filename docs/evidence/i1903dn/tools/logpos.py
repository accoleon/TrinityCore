import os,sys,importlib.util,statistics as st,math
from collections import defaultdict,Counter
from importlib.machinery import SourceFileLoader
from pathlib import Path
T=os.environ["WOW_REPO"]+"/tools/mplus-compare/"; sys.path.insert(0,T)
l=SourceFileLoader("mc",T+"mplus-compare"); m=importlib.util.module_from_spec(importlib.util.spec_from_loader("mc",l)); sys.modules["mc"]=m; l.exec_module(m)
D=[]
for run in ["26019547","26582959","26968381","26976463","27177711","27217303","27263458"]:
    ref=m.resolve_ref(run,m.WclCache(Path(os.environ["RUNTIME_ROOT"]+"/cache/warcraftlogs"))); pl=ref.players(); P=ref.positions(); r=m.align.ref_side(ref,0,700)
    act=ref.master()[0]
    tank=[a for a,p in pl.items() if p.get("role","").lower().startswith("tank")]
    d=defaultdict(lambda:[1e9,0,Counter()]); 
    evs=ref.events("DamageDone","Friendlies",0,700)
    eid={a for a,x in act.items() if (x.get("gameID")==245567)}; sid={a for a,x in act.items() if x.get("gameID")==245855}
    al=defaultdict(Counter)
    for e in evs:
        t=ref.fs(e["timestamp"]); 
        src=e.get("sourceID"); 
        owner=act.get(src,{}).get("petOwner") or src
        al[int(t)][owner]+=e.get("amount",0)+e.get("absorbed",0)
        if e.get("targetID") in eid:
            k=f'{e["targetID"]}.{e.get("targetInstance",0)}'; v=d[k]; v[0]=min(v[0],t);v[1]=max(v[1],t); v[2][owner]+=e.get("amount",0)+e.get("absorbed",0)
    for k,(a,b,c) in sorted(d.items(),key=lambda x:x[1][0]):
        p=ref.near(k,a,30) if hasattr(ref,"near") else m.near_sample(P.get(k),a,30)
        if not p: print(run,round(a),"nopos",len(P.get(k,[]))); continue
        row=[]
        for dt in (0,2,4,6):
            q=m.near_sample(P.get(f"{tank[0]}.0"),a+dt,2); tk=math.hypot(q[1]-p[1],q[2]-p[2]) if q else -1
            near=[]
            for key,_ in P.items():
                x=m.near_sample(P[key],a+dt,1.0); aid=int(key.split('.')[0])
                if x and aid not in pl and aid not in eid and act.get(aid,{}).get("type")=="NPC" : near.append(math.hypot(x[1]-p[1],x[2]-p[2]))
            row.append(f"tank{tk:.0f} n8={sum(z<=9 for z in near)}/{sum(z<=50 for z in near)}")
        sh={pl.get(g,{"spec":"?"})["spec"].split('-')[-1][:6]:f"{x/1e6:.1f}({100*x/max(1,sum(al[s][g] for s in range(int(a),int(b)+1))):.0f}%)" for g,x in c.most_common(5)}
        ds={pl[g]["spec"].split('-')[-1][:5]: (lambda q: round(math.hypot(q[1]-p[1],q[2]-p[2])) if q else None)(m.near_sample(P.get(f"{g}.0"),a+3,2)) for g in pl}
        print(run,f"{a:.0f}+{b-a:.0f}",(round(p[1]),round(p[2])),row,sh,ds)
