import sys,glob,math,statistics as S,collections as C,os
sys.path.insert(0,"/home/accoleon/wowmidnight/stacks/active/i1903jc/tree/docs/evidence/i1903dw/scripts"); os.chdir(os.path.dirname(os.path.abspath(__file__)))
from echo import load
CX,CY=float(sys.argv[1]),float(sys.argv[2])
for f in sorted(glob.glob("ref/*.json")):
    d,P,at,ev,echoes,fur=load(f)
    if d["key"]<18: continue
    t0=min(e["timestamp"] for e in ev if e.get("abilityGameID")==1242860)-5000
    print("==",f[4:22],"+%d"%d["key"],"boss at (time, bearing deg, yd from centre):")
    b=[]; 
    for e in ev:
        if e.get("abilityGameID") in(1242860,1297792,1297797,1243002) and e["type"] in("cast","begincast") and e.get("x") and e.get("resourceActor")==1:
            x,y=e["y"]/100-CX,-e["x"]/100-CY; b.append("%d:%d/%.0f"%((e["timestamp"]-t0)/1000,math.degrees(math.atan2(y,x)),math.hypot(x,y)))
    print("  ",*dict.fromkeys(b))
    print("   echoes",*["%d:%d/%.0f"%((v["t"]-t0)/1000,math.degrees(math.atan2(-v["pos"][0]-CY,v["pos"][1]-CX)),math.hypot(v["pos"][1]-CX,-v["pos"][0]-CY)) for v in sorted(echoes.values(),key=lambda v:v["t"]) if v["pos"]])
