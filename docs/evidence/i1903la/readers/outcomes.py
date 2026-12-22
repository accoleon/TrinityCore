"""outcomes.py LOGDIR OURS.pkl...: how each ability aimed at the tank ends (hit, dodge, parry, miss, block, immune), logs beside ours, and Rumbling Ward's pulses a cast and
players a pulse."""
import sys,glob,pickle,collections as C,statistics as S
from common import log
L=[log(p) for p in sorted(glob.glob(sys.argv[1]+"/[BG]*.pkl"))]; O=[r for f in sys.argv[2:] for r in pickle.load(open(f,"rb"))]
HT={0:"miss",1:"hit",2:"crit",4:"block",7:"dodge",8:"parry",10:"immune",16:"resist"}
def tab(RR,brm=None):
    D=C.defaultdict(C.Counter)
    for r in RR:
        for x in r["hits"]:
            if x[4]=="tank" and x[2]!=1 and not x[9]: D[x[2]][HT.get(x[8],x[8])]+=1
    return D
a,b=tab(L),tab(O); g=tab([r for r in L if r["name"][:3]=="BrM"])
ab={k:v for r in L for k,v in r["abil"].items()}
for s in sorted(set(a)|set(b)):
    if sum(a[s].values())+sum(b[s].values())>5: print(s,ab.get(s),"| logs",dict(a[s]),"| Brewmaster logs",dict(g[s]),"| ours",dict(b[s]))
def pulses(r):
    h=sorted((x[1],x[0]) for x in r["hits"] if x[2]==1296519); w=[]
    for k,t in h:
        if w and w[-1][0]==k and t-w[-1][1]<.4: w[-1][2]+=1
        else: w.append([k,t,1])
    g=[]
    for k,t,n in w:
        if g and g[-1][0]==k and t-g[-1][2]<3.5: g[-1][2]=t; g[-1][3]+=1
        else: g.append([k,t,t,1])
    return [x[3] for x in g],[x[2] for x in w],[round(b[1]-a[1],1) for a,b in zip(w,w[1:]) if a[0]==b[0] and b[1]-a[1]<3.5],[round(b[1]-a[1],1) for a,b in zip(g,g[1:]) if a[0]==b[0]]
q=lambda v:[round(sorted(v)[int(p*(len(v)-1))],1) for p in(0,.25,.5,.75,1)] if v else None
for n,RR in(("logs",L),("ours",O)):
    P=[pulses(r) for r in RR]; print("Rumbling Ward",n,"pulses a cast",q([y for p in P for y in p[0]]),"players a pulse",q([y for p in P for y in p[1]]),"between pulses",q([y for p in P for y in p[2]]),"between casts",q([y for p in P for y in p[3]]),"casts",sum(len(p[0]) for p in P))
