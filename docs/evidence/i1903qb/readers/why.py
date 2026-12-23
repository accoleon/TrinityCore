"""why.py PICKLES: every walk of walks.py with: tank in combat share, creatures it leaves, latest pull chosen, and rows."""
import sys,json,math,collections as C
sys.path.insert(0,'r')
import mj,keys
from walks import setup
for P in mj.load(sys.argv[1]):
    if P["lv"]!=20: continue
    o,m,tk,D=setup(P)
    if m[4] is None: continue
    a,b=m[4],m[5] or len(o["cls"]); ev=P["ev"]
    dr=lambda s:any(x<=s<y for x,y in D)
    W=[s for s in range(int(a),int(b)) if o["cls"][s]=="walk" and not dr(s)]
    R=[]
    for s in W:
        if R and s-R[-1][1]<=4: R[-1][1]=s;R[-1][2]+=1
        else: R.append([s,s,1])
    pos=[(e[0],e[5],e[6]) for e in ev if e[1]==tk and e[5] is not None]
    print("##",P["s"],"total",len(W))
    for x,y,n in R:
        q=[p for p in pos if x-.5<=p[0]<=y+1.5]
        nx=next((e for e in ev if e[1]==tk and e[0]>=y-3 and e[2]=="pull" and e[3]=="pull" and e[4].get("result")=="pulling"),None)
        nk=[(round(e[0]),e[4]["target"][:18] if "target" in e[4] else e[4].get("name")) for e in ev if e[2]=="damage" and e[3]=="done" and x<=e[0]-0 <=y+12][:1]
        ic=[e for e in ev if e[1]==tk and x-2<=e[0]<=y+1 and "in_combat" in e[4]]
        r=C.Counter(f"{e[2]}.{e[3]}:{e[4].get('why') or e[4].get('result') or e[4].get('step') or e[4].get('what') or ''}"[:48] for e in ev if e[1]==tk and x-1<=e[0]<=y+1 and e[2] in("pull","carry","passage","navlink","run","spacing","encounter","move","follow","way"))
        print(f"  {x}-{y} {n}s ({q[0][1]:.0f})->({q[-1][1]:.0f}) combat {C.Counter(bool(e[4]['in_combat']) for e in ic).most_common(2)} next pull {nx and (round(nx[0]),nx[4]['name'],nx[4]['picker'])} first hit {nk} | {dict(r.most_common(6))}")
