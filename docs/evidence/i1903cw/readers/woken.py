"""Packs on no pull that joined, over the 56 keys: per spawn set how often, what woke it, deaths within 100 s; and per wipe the ones that joined in the 100 s before it."""
import json,collections
from pages import OUT,EV
W=json.load(open(OUT+"wipes.json")); C=collections.defaultdict(list); near=collections.defaultdict(list); keys=0
for n in range(17,24):
    r=json.load(open(OUT+"lq23-report/report.json" if n==23 else f"{EV}i1903lq{n}/report/report.json"))["sets"]; s=r.get(f"lq{n}") or next(iter(r.values()))
    for k in s["keys"]:
        keys+=1; d=[x["t"] for x in k["deaths_list"]]
        for w in k["off_route"]["wakes"]:
            m=k["off_route"]["members"].get(str(w["member"]),"?").split("-")[-1][:5]; nm="+".join(f"{v} {a}" for a,v in w["names"].items())
            C[nm+" "+",".join(str(x)[-3:] for x in w["spawns"][:3])].append((n,k["key"],w["t"],w["why"],m,sum(0<x-w["t"]<100 for x in d)))
            near[f"lq{n}",k["key"]].append((round(w["t"]),nm,w["why"],m,w["spell"],round(w["yards"].get(str(w["member"]),-1)) if w["member"] else None))
for a,v in sorted(C.items(),key=lambda x:-sum(y[5] for y in x[1]))[:16]: print(f"{len(v):3} joins in {len({x[:2] for x in v})} of {keys} keys, {sum(x[5] for x in v)} deaths within 100 s: {a}; {dict(collections.Counter(x[3] for x in v))}; {dict(collections.Counter(x[4] for x in v))}")
print()
for o in W:
    print(o["db"],o["kid"],o["key"],o["place"],o["first"],[x for x in near[o["db"],o["key"]] if o["first"]-110<x[0]<=o["wipe"]])
