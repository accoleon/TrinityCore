"""Threat from the damage alone (tank 10.5 a point, others 1) per trash creature: seconds a member is over 110 % of the tank, by second since the creature's first strike; lag of the members' first strike behind the tank's."""
import sys, collections as C, statistics as st
sys.path.insert(0,'/home/accoleon/wowmidnight-runtime/evidence/i1903pq')
import blood_open as B
agg=C.defaultdict(list)
for i in "26968381 22980036 aa ab ac ad ba bb bc bd".split():
    d=B.load(i); t=d["tank"]; real={u["key"]:u for u in d["units"] if u["real"] and not u["touch"]}
    H=C.defaultdict(list)
    for x in d["done"]:
        u=real.get(x[4])
        if u and x[0]>=u["start"]-.05 and not any(b[0]<=x[0]<=(b[1] or 0) for b in d["boss"].values()): H[x[4]].append((x[0],x[1],x[5]))
    over=C.Counter(); lag=[]; n=0; tk={1:[],2:[],3:[],5:[]}; mx={1:[],2:[],3:[],5:[]}
    who=C.Counter()
    for k,v in H.items():
        v.sort(); a=v[0][0]; n+=1; cum=C.Counter(); j=0
        f0=next((x[0] for x in v if x[1]==t),None); fm=next((x[0] for x in v if x[1]!=t),None)
        if f0 is not None and fm is not None: lag.append(fm-f0)
        for q in range(1,61):           # quarter seconds up to 15 s
            T=a+q/4
            while j<len(v) and v[j][0]<=T: cum[v[j][1]]+=v[j][2]*(10.5 if v[j][1]==t else 1); j+=1
            top=max(((c,m) for m,c in cum.items() if m!=t),default=(0,''))
            if top[0]>1.1*cum[t]: over[int((q-1)/4)]+=.25; who[top[1]]+=.25
            if q in(4,8,12,20): tk[q//4].append(cum[t]/10.5e3); mx[q//4].append(top[0]/1e3)
    lag.sort(); L=lambda q:round(lag[int(len(lag)*q)],1)
    print(f"{i:9} {t:6} creatures {n}: member first strike behind the tank's q10/25/50/75 {L(.1)} {L(.25)} {L(.5)} {L(.75)}; median k on it after 1/2/3/5 s: tank "+"/".join(f"{st.median(tk[q]):.0f}" for q in tk)+" top member "+"/".join(f"{st.median(mx[q]):.0f}" for q in mx)+"; creature-seconds over 110 % by second: "+" ".join(f"{over[s]:.0f}" for s in range(0,10))+f" sum {sum(over.values()):.0f}", who.most_common(4))
