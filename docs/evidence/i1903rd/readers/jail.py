"""Seconds of each jail_wait of the ridge until the draw's next row, and what the row says."""
import pickle
for d in("qr","qz"):
  for k in"aa ab ac ad ba bb bc bd".split():
    P=pickle.load(open(f"/tmp/i1903rd/s_{d}_{k}.pkl","rb"));w=None
    for e in P["ev"]:
      if (e[2],e[3])!=("pull","chain"): continue
      p=e[4];r=p.get("result")
      if r in("member_wait",):continue
      if r=="jail_wait" and not w and p.get("chain",0) in(1160,1230,1250): w=(e[0],p)
      elif w and r in("jail_leave","draw","gathered","target","stand"):
        q=w[1];print(d,k,f'{w[0]:.1f} +{e[0]-w[0]:.1f}s why={q.get("why")} next={q.get("name")} leg_yd={q.get("leg_yd"):.0f} prison_ms={q.get("prison_ms")} party_ms={q.get("party_ms")} -> {r} why={p.get("why")}');w=None
