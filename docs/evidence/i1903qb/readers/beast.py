"""Bonded Beasttamer 245145 in the retail logs: where it stands as it casts Shoot, against the tank's latest position; and its path in Nalorakk's pull."""
import sys,glob,pickle,math,bisect,collections as C,statistics as S
sys.path.insert(0,'/home/accoleon/wowmidnight/stacks/active/i1903qb/tree/docs/evidence/i1903la/readers')
E=int(sys.argv[1]) if len(sys.argv)>1 else 245145; all_=[]; step=[]; far=[]
for p in sorted(glob.glob('logs/**/*.pkl',recursive=True)):
    D=pickle.load(open(p,'rb')); A=D["actors"]; P=D["players"]; s0=D["s0"]
    pos=C.defaultdict(list); beast=C.defaultdict(list); taken=C.Counter()
    for k,v in D.items():
        if not isinstance(v,list): continue
        for e in v:
            if not isinstance(e,dict): continue
            if "x" in e:
                who=e.get("sourceID") if e.get("resourceActor")==1 else e.get("targetID")
                inst=(e.get("sourceInstance") if e.get("resourceActor")==1 else e.get("targetInstance")) or 0
                t=(e["timestamp"]-s0)/1e3
                if who in P: pos[who].append((t,e["x"]/100,e["y"]/100))
                elif (A.get(who) or {}).get("gameID")==E: beast[(who,inst)].append((t,e["x"]/100,e["y"]/100,e["type"]))
            if e.get("type")=="damage" and e.get("targetID") in P and e.get("abilityGameID")==1: taken[e["targetID"]]+=1
    tank=taken.most_common(1)[0][0]; T=sorted(pos[tank]); tt=[x[0] for x in T]
    print(p.split('/')[-1],"units",len(beast),"tank rows",len(T))
    for u,L in sorted(beast.items(),key=lambda x:min(x[1])[0]):
        L=sorted(set(L)); d=[]
        for t,x,y,ty in L:
            i=bisect.bisect(tt,t); c=[T[j] for j in(i-1,i) if 0<=j<len(T)]; b=min(c,key=lambda q:abs(q[0]-t))
            if abs(b[0]-t)<=1.5: d.append((math.dist((x,y),b[1:]),t))
        all_+= [q[0] for q in d]
        trav=sum(math.dist(a[1:3],b[1:3]) for a,b in zip(L,L[1:]))
        if d: print("  unit",u[1],f"{L[0][0]:.0f}-{L[-1][0]:.0f}s from ({L[0][1]:.0f},{L[0][2]:.0f}) to ({L[-1][1]:.0f},{L[-1][2]:.0f}) moved {trav:.0f} yd; yd to tank median {S.median(q[0] for q in d):.0f} max {max(d)[0]:.0f} n {len(d)}")
q=sorted(all_); print("all yd to tank 10/25/50/75/90/95 %:",[round(q[int(f*(len(q)-1))],1) for f in(.1,.25,.5,.75,.9,.95)],len(q))
