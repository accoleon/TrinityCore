"""every Skull Bash outside 4 s of a bellow: health, what hit within 3 s; and in-throws Bear Form exits"""
import sys; sys.path.insert(0,str(__import__("pathlib").Path(__file__).resolve().parent.parent / "i1903hp"))
from dps_compare import *
sp=mpc.Spells(); c,pulls=ours(sys.argv[1],[int(sys.argv[2])])
for k,t,m,o,run in pulls:
    g=next(x for x,y in m.items() if y=="Feral")
    E=[((tt-o)/1e3,ty,json.loads(p)) for tt,ty,p in c.execute("select t,type,payload from event where run_id=? and guid=? and t between ? and ? and type in('taken','cast_verified','cast_unverified') order by t,id",(run,g,o,o+t*1e3))]
    B=[e[0] for e in E if e[1]=="taken" and e[2].get("spell") in(1234681,1235125) and e[2].get("kind")!="periodic"]
    for e in E:
        if e[1]!="taken" and e[2]["spell"]==106839:
            near=min((e[0]-b for b in B if e[0]-b>-.5),default=99)
            hits=[(round(x[0]-e[0],1),sp.name(x[2]["spell"])[:16],round((x[2].get("amount") or 0)/1e3)) for x in E if x[1]=="taken" and -.4<x[0]-e[0]<3 and x[2].get("spell")]
            print(k,round(e[0],1),"after bellow %.1f"%near,hits)
