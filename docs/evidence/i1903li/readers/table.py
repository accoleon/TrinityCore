import sys,statistics as S,collections as C,pickle
from lib import *
def show(tag,L):
    print("==",tag); by=C.defaultdict(list)
    for a in L: by[(a["aura"],a["name"],a["type"])].append(a)
    for k,v in sorted(by.items(),key=lambda x:-len(x[1])):
        d=sorted(a["age"] for a in v if a["why"]=="dispel"); q=lambda f:d[min(len(d)-1,int(f*len(d)))] if d else None
        print(k,f"n {len(v)} dispelled {len(d)} = {len(d)/len(v):.2f}, time median {q(.5)} p90 {q(.9)} max {q(.999)}; ends",dict(C.Counter(a["why"] for a in v)),"by",dict(C.Counter((a["by"],a["spell"]) for a in v if a["by"])),
          f"ticks/aura {sum(a['ticks'] for a in v)/len(v):.1f} own dmg/aura {sum(a['dmg'] for a in v)/len(v)/1e3:.0f}k splash {sum(a['splash'] for a in v)/len(v)/1e3:.0f}k", "bearers",dict(C.Counter(a["bearer"] for a in v)))
if __name__=="__main__":
    G=logs("/home/accoleon/wowmidnight-runtime/evidence/i1903la/work","logdisp.pkl","logtypes.txt"); show("logs",G)
    O=[]
    for db,r in(("jx.sqlite",3),("la.sqlite",2),("ks.sqlite",4)):
        L=ours(db,r); O+=L
        for l in sorted({a["level"] for a in L},key=str): show(f"{db} {r} +{l}, {len({a['party'] for a in L if a['level']==l})} parties",[a for a in L if a["level"]==l])
    pickle.dump((G,O),open("apps.pkl","wb"))
