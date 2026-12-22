import tl,json,collections
C=collections.Counter()
for s,p in sorted(tl.P.items()):
    seen=set()
    for r in tl.rows(s,0,p["boss"] or 3000,"feature='controller' and type='order' and payload like '%\"kind\":\"gate\"%' and payload like '%\"step\":\"use\"%'"):
        d=json.loads(r[7]); C[(p["level"],d.get("state"),d.get("reason"))]+=1
for k,v in sorted(C.items()): print(v,k)
