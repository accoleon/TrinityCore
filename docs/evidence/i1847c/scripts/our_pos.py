import sqlite3, sys, statistics as st
con = sqlite3.connect(f"file:{sys.argv[1]}?mode=ro", uri=True)
eids = [int(x) for x in sys.argv[2].split(",")]
bins = [(162,165),(165,168.3),(168.3,171),(171,174),(174,177),(177,181),(181,185),(185,190)]
for lo, hi in bins:
    xs=[]; ys=[]; zone=0; tip=0
    for eid in eids:
        o, = con.execute("select opened_ms from encounter where id=?", (eid,)).fetchone()
        guids = [g for g, in con.execute("select guid from encounter_player where encounter=?", (eid,))]
        for g in guids:
            r = con.execute("select x,y from event where guid=? and t between ? and ? and x is not null order by t desc limit 1", (g, o+int(lo*1000), o+int(hi*1000))).fetchone()
            if not r: continue
            x,y=r; xs.append(x); ys.append(y)
            if 648<=x<=692 and -20<=y<=20: zone+=1
            if x>=680: tip+=1
    print(f"{lo:5.1f}-{hi:5.1f}: n {len(xs)} x med {st.median(xs):.1f} p10 {sorted(xs)[len(xs)//10]:.1f} p90 {sorted(xs)[9*len(xs)//10]:.1f}  y med {st.median(ys):.1f}  in zone {zone} x>=680 {tip}")
