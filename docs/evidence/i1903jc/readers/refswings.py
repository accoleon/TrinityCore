"""refswings.py REFDIR: Nalorakk's swings at the tank in the stored kills: seconds, gaps, hit types, by second of the 65 s cycle."""
import sys,json,glob,collections as C
H=C.Counter(); per=C.Counter(); n=0; ht=C.Counter(); sec=0
for f in sorted(glob.glob(sys.argv[1]+"/*.json")):
    d=json.load(open(f)); a,b=d["win"]; tank={s["actor_id"] for s in d["specs"] if s["role"]=="tank"}; sp=[s.get("spec") or s.get("type") for s in d["specs"] if s["role"]=="tank"]
    r=[e for e in d["taken"] if e["type"]=="damage" and e["abilityGameID"]==1 and e.get("targetID") in tank]
    t=[(e["timestamp"]-a)/1000 for e in r]
    for e in r: ht[e.get("hitType")]+=1
    for x in t:
        if x<130: H[int(x%65)]+=1
    n+=2; sec+=(b-a)/1000
    print(d["key"],sp,round((b-a)/1000),len(t),[round(x,1) for x in t[:32]])
print(ht, round(sum(ht.values())/sec*60,2)); print([(s,round(H[s]/n,2)) for s in range(65)])
