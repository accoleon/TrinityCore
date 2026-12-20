import json,sys
for arg in sys.argv[1:]:
    P=json.load(open(arg)); bursts=m=n=0; secs=0
    for p in P:
        a=p["players"]["Warrior-Arms"]; d=sorted(a["damage"]); secs+=a["seg_combat_s"]
        cl=[x[0] for x in d if x[1]==845]; sst=[x[0] for x in d if x[1]==445579]
        b=[]
        for t in cl:
            if not b or t-b[-1]>0.3: b.append(t)
        bursts+=len(b); m+=sum(1 for t in b if any(t-0.1<=s<=t+0.5 for s in sst)); n+=len(sst)
    print(f"{arg}: Cleaves {bursts}, with a Slayer's Strike {m} ({m/max(bursts,1):.2f}); Slayer's Strike {n} = {n/secs*60:.1f} per combat minute")
