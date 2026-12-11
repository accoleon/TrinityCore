import json,collections,statistics as st
pts=json.load(open('/tmp/i1716u/refpts.json'))
P=[p for p in pts if (p[6]>=2 or p[3]<=2) and p[4]>0 and abs(p[2]-p[3])<=1]
G=collections.defaultdict(lambda: collections.defaultdict(list))
for p in P: G[(p[0][:6],p[1][-4:],p[7])][p[3]].append(p[4])
for g,byn in sorted(G.items()):
    if sum(len(v) for v in byn.values())<6: continue
    print(g, ' '.join(f"{n}:{st.median(v):.3f}({len(v)})" for n,v in sorted(byn.items())))
