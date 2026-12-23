"""join.py PKL FROM TO: per creature engaged in the window: when, spawn, in_pack, victim, where; its first damage taken from the party in the 3 s before and after (who, spell), and the nearest member then."""
import sys,pickle,math
P=pickle.load(open(sys.argv[1],"rb")); a,b=float(sys.argv[2]),float(sys.argv[3]); L={}; E=[]
ev=P["ev"]
for i,(s,g,f,y,d,x,z) in enumerate(ev):
    if g in P["mem"] and x is not None: L[g]=(x,z,s)
    if f=="pull" and y=="engaged" and a<=s<=b:
        near=sorted((round(math.dist(p[:2],(d["x"],d["y"]))),P["mem"][h][:4]) for h,p in L.items() if s-p[2]<5)
        E.append((s,d,near))
for s,d,near in E:
    hits=[(round(t-s,2),P["mem"].get(g,"?")[:5],q.get("spell") or q.get("spell_id"),q.get("amount")) for t,g,f,y,q,_,_ in ev if s-4<t<s+1.0 and f=="damage" and q.get("target_guid")==d["guid"]][:4]
    print("%.2f %s %s spawn %s in_pack %s -> %s at %.0f,%.0f near %s hits %s"%(s,d["name"],d["guid"][-6:],d["spawn_id"],d.get("in_pack"),d["victim"],d["x"],d["y"],near[:3],hits))
