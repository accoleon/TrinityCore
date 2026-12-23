"""Escapes from Rotten Ground that keep a member 5 s and more: seconds, and the seconds it stood still (its recorded place unchanged)."""
import pickle
for d in("qr","qz"):
  n=0;tot=0;L=[]
  for k in"aa ab ac ad ba bb bc bd".split():
    P=pickle.load(open(f"/tmp/i1903rd/s_{d}_{k}.pkl","rb"));last={}
    for e in P["ev"]:
      t,g,f,y,p=e[:5]
      if f=="avoid" and y=="hazard" and p.get("what") in("ground","strike"): last[g]=(t,p)
      if f=="owner" and y=="release" and p.get("owner")=="hazard" and p.get("held_ms",0)>=5000 and g in last:
        q=last[g][1]
        if q.get("spell_id")==1297701:
          pos=[(c[5],c[6]) for c in P["ev"] if c[1]==g and t-p["held_ms"]/1000+2<=c[0]<=t-0.1 and c[5]]
          still=pos and max(abs(a-pos[0][0])+abs(b-pos[0][1]) for a,b in pos)<1
          n+=1;tot+=p["held_ms"]/1000;L.append((k,round(t),P["mem"][g][:4],round(p["held_ms"]/1000,1),"still" if still else "walks"))
  print(d,n,round(tot),"s",L)
