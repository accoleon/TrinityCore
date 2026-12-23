"""overlap.py DIR: why the next pull was not brought to a running fight, by the straight distance of the refused pull: seconds from its first `far`
refusal until the pull was engaged or brought, and how much of that wait each larger bound would have opened."""
import sys,os,pickle,re
from collections import defaultdict
tot=defaultdict(lambda:[0,0.0])
for fn in sorted(os.listdir(sys.argv[1])):
    P=pickle.load(open(sys.argv[1]+"/"+fn,"rb")); ev=P["ev"]; per={}
    why=defaultdict(int)
    for s,g,f,y,d,x,z in ev:
        if f=="pull" and y=="leftover" and d.get("why"):
            for w in str(d["why"]).split(","): why[w.split(":")[-1]]+=1
    far=[(s,d) for s,g,f,y,d,x,z in ev if f=="pull" and y=="leftover" and "far" in str(d.get("why",""))]
    seen={}
    for s,d in far:
        n=re.search(r"(\d+):far",str(d["why"])); n=n.group(1) if n else "?"
        yd=float(d.get("beside_yd") or d.get("yd") or -1)
        if n not in seen or yd<seen[n][1]: seen[n]=(s,yd,d)
    print(P["s"],dict(why),[(n,round(a),round(b)) for n,(a,b,_) in seen.items()])
