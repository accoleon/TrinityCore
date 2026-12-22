#!/usr/bin/env python3
import sys; sys.path.insert(0,'.')
from lib import *
for b in ("sent","nal"):
  for lv in range(21,26):
    f=Fight(b,lv); r={}
    for e in f.ev["BuffsF"]:
        if e.get("abilityGameID") in (2825,32182,80353,390386,264667,1236616,1236994,1236998,1295132,1230866,241309,1235110) and e.get("targetID") in f.spec: r.setdefault((e["abilityGameID"],e["type"]),[]).append((round(f.t(e)),f.who(e["targetID"])))
    print(b,lv,r)
