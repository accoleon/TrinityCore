import tl,json,collections
for s,p in sorted(tl.P.items()):
    H=[];o=None; b=p["boss"] or 3000
    for r in tl.rows(s,0,b,"subsystem='Group' and feature='lead' and type='regroup'"):
        d=json.loads(r[7]); x=d.get("result")
        if x=="holding" and o is None: o=(r[0],d)
        elif x in("gathered","gave_up") and o: H.append((o[0],r[0]-o[0],x,o[1].get("why"),r[7][60:] if x=="gave_up" else "",o[1].get("straggler_motion"),o[1].get("straggler_standing"))); o=None
    print(s,"holds",len(H),"sum",round(sum(h[1] for h in H)),"over 5 s:",[(round(h[0]),round(h[1]),h[2],h[3],h[5],h[6]) for h in H if h[1]>5])
