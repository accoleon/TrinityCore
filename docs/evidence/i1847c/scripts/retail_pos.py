import json, sys, statistics as st, collections
d = json.load(open(sys.argv[1]))
# bins: per fight, per player, last position within each 2s bin
bins = [(162,165),(165,168.3),(168.3,171),(171,174),(174,177),(177,181),(181,185),(185,190)]
for lo, hi in bins:
    xs=[]; ys=[]; zone=0; n=0; tip=0; cross=0
    for f in d:
        t0=f["t0"]; last={}
        for e in f["dmg"]:
            t=(e["timestamp"]-t0)/1000
            if lo<=t<hi and "x" in e and e.get("targetID") is not None:
                last[e["targetID"]]=(e["y"]/100.0, e["x"]/100.0)
        for x,y in last.values():
            xs.append(x); ys.append(y); n+=1
            if 648<=x<=692 and -20<=y<=20: zone+=1
            if x>=680: tip+=1
    if xs:
        print(f"{lo:5.1f}-{hi:5.1f}: n {n} x med {st.median(xs):.1f} p10 {sorted(xs)[len(xs)//10]:.1f} p90 {sorted(xs)[9*len(xs)//10]:.1f}  y med {st.median(ys):.1f}  in zone {zone} x>=680 {tip}")
