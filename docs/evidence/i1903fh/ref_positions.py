#!/usr/bin/env python3
import sys; sys.path.insert(0,'.')
from lib import *
import math
for lv in range(21,26):
    f=Fight("nal",lv)
    print(lv,"fury aura", [(round(f.t(e),1),e["type"]) for e in f.ev["BuffsE"] if e.get("abilityGameID")==1243002])
    pos={}
    for e in f.ev["DamageDoneF"]:
        if f.name(e["targetID"])=="Nalorakk" and e.get("resourceActor")==2 and "x" in e: pos[int(f.t(e))]=(e["x"]/100,e["y"]/100,e.get("facing",0)/100)
    tk={}
    for k in ("DamageDoneF","HealingF","CastsF"):
        for e in f.ev[k]:
            who=e.get("sourceID") if e.get("resourceActor")==1 else e.get("targetID")
            if who==f.tank and "x" in e: tk[int(f.t(e))]=(e["x"]/100,e["y"]/100)
    for lo,hi in ((26,40),(46,72),(114,142)):
        print("  ", " ".join(f"{t}:({pos[t][0]:.0f},{pos[t][1]:.0f}|{math.dist(pos[t][:2],tk[t]) if t in tk else -1:.0f})" for t in range(lo,hi) if t in pos))
