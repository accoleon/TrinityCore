"""net.py: a hit of each spell after reductions and before shields, by run set and spec, k and share of maximum health."""
from common import *
G={"ref24":[ref("26582959")],"ref20":[ref("22537757")],"refall":[ref(s) for s in REFS],"ours24":[ours(n) for n in P24],"ours20":[ours(n) for n in P20]}
K={}
for sp in(RS,BLEED,FEAST,BOLT,GROUND):
    for lab,rs in G.items():
        v=collections.defaultdict(list); a=[]
        for r in rs:
            for h in r.hits:
                if h[2]==sp and h[1]!=r.tank: 
                    net=(h[5] if r.kind=="ours" else h[6]+h[7])/1e3; v[r.role[h[1]].split("-")[-1]].append(net); a.append((net,h[7]/1e3,net*1e3/h[9] if h[9] else 0, h[5]/1e3))
        print(NAME[sp],lab,"net",q([x[0] for x in a]),"absorbed share",round(sum(x[1] for x in a)/max(1,sum(x[0] for x in a)),2),"net/maxhp",q([x[2] for x in a]), {k:round(st.median(x)) for k,x in v.items()} if len(rs)<8 else "")
