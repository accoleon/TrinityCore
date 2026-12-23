"""Each draw of the ridge (pulls 25 to Sentinel): begin, end, tank's walked yards against the straight line, rows of its approach."""
import pickle,sys,math,collections
for d in ("qr","qz"):
  for k in "aa ab ac ad ba bb bc bd".split():
    P=pickle.load(open(f"/tmp/i1903rd/s_{d}_{k}.pkl","rb"));ev=P["ev"]
    tank=[g for g,n in P["mem"].items() if n.startswith("Bloo")][0]
    T=[e for e in ev if e[1]==tank]
    pos=[(e[0],e[5],e[6]) for e in T if e[5]]
    cur=None
    for e in T:
      if (e[2],e[3])!=("pull","chain"): continue
      p=e[4];r=p.get("result")
      if r=="begin": cur=dict(t=e[0],c=p.get("chain"),n=p.get("living"),x=e[5],y=e[6])
      elif cur and r in("gathered","aborted","dropped") and p.get("chain")==cur["c"]:
        c=cur["c"]
        if c and c%100000>=1250 or (cur["y"] or -9999)>-5545 and (cur["x"] or 0)>4470:
          pts=[q for q in pos if cur["t"]<=q[0]<=e[0]]
          w=sum(math.hypot(a[1]-b[1],a[2]-b[2]) for a,b in zip(pts,pts[1:]))
          far=max((math.hypot(q[1]-pts[0][1],q[2]-pts[0][2]) for q in pts),default=0)
          cnt=collections.Counter(x[4].get("result") for x in T if x[2]=="pull" and x[3] in("approach","chain") and cur["t"]<=x[0]<=e[0])
          keep={q:cnt[q] for q in("detour","blocked","taken_along","jail_wait","jail_leave","shelter_wait","wind_wait","skip") if cnt[q]}
          print(d,k,f'{cur["t"]:.0f}-{e[0]:.0f} {e[0]-cur["t"]:.0f}s chain={c} n={cur["n"]} from=({cur["x"]:.0f},{cur["y"]:.0f}) walked={w:.0f} far={far:.0f} pack={p.get("pack")}',keep)
        cur=None
