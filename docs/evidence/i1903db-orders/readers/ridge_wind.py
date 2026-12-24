"""Harsh Winds 1252825 in each log from the Shroud to the end of the ridge fight: when and where it hits a member, and where the members stand as it blows."""
from logs import *
import collections
for run in RUNS:
    L=Log(run); ref=L.ref; hit=collections.defaultdict(list)
    for e in ref.events("DamageTaken",check=False):
        if e.get("abilityGameID") in (1252825,1252826) and 740<ref.fs(e["timestamp"])<960:
            a=e["targetID"]; t=ref.fs(e["timestamp"]); 
            if a in L.spec: hit[int(t)].append((L.spec[a].split("-")[1][:5],L.at(a,t)))
    print("==",run,"first hits of the ridge",[round(L.spawn[s].t) for s in (12195071,12195085,12195087,12195082) if s in L.spawn])
    for t in sorted(hit)[::2]: print("  ",t," ".join(f"{n}{p and (round(p[0]),round(p[1]))}" for n,p in hit[t][:5]))
