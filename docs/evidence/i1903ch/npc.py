# logs: during the draw, member's yards to the nearest fighting creature, and how many creatures are nearer the tank's line; who strikes what
import sys,os,math,collections,statistics as st
sys.argv=["x","none"]; src=open(os.environ["CLAUDE_JOB_DIR"]+"/tmp/foc2.py").read().split("def show")[0]; exec(src)
for lo,hi in((0,10),(10,20),(20,30)):
  A=[];B=[];n=0
  tk_dmg=0; mem_dmg=0
  for rid in ("26968381","26976463","27177711","27217303","27263458","26582959"):
    r=m.resolve_ref(rid,m.WclCache(m.runtime_root()/"cache"/"warcraftlogs")); p=r.players(); ac,_=r.master(); pos=r.positions()
    E=list(m.ref_damage_events(r,0,None)); t0=min(r.fs(e["timestamp"]) for e in E if ac.get(e.get("targetID"),{}).get("gameID") in(241874,241876,241872,241911) and e.get("sourceID") in p)
    role={k:v["spec"].split("-")[1] for k,v in p.items()}; tk=[k for k,v in role.items() if v in("Blood","Brewmaster","Guardian","Protection","Vengeance")][0]
    npc=[k for k in pos if ac.get(int(k.split(".")[0]),{}).get("gameID") in(241874,241876,241872,241911,241809,241808,241812)]
    if lo==0: print(rid,"npc tracks",len(npc))
    for t in range(lo,hi):
        a=r.near(f"{tk}.0",t0+t,2) or r.near(str(tk),t0+t,2)
        N=[x for k in npc for x in[r.near(k,t0+t,1)] if x]
        if not a or not N: continue
        A+= [math.dist(a[1:3],x[1:3]) for x in N]
        for k in p:
            if k==tk: continue
            b=r.near(f"{k}.0",t0+t,2) or r.near(str(k),t0+t,2)
            if b: B.append(min(math.dist(b[1:3],x[1:3]) for x in N))
  Q=lambda v:"/".join(f"{sorted(v)[int(len(v)*q)]:.0f}" for q in(.1,.25,.5,.75,.9)) if v else "-"
  print(lo,hi,"creature to tank",Q(A),"| member to nearest creature",Q(B),len(B))
