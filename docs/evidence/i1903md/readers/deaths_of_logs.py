"""The deaths and resurrections of the ranked logs (logs.json of logs.py): role, spell, delay, what followed."""
import json,collections as C
from statistics import median
L=json.load(open("logs.json")); by=C.Counter(); delay=C.defaultdict(list); nor=C.Counter(); tot=C.Counter(); spells=C.Counter(); surv=[];combo=C.Counter();second=[]
for r in L:
    role=r["role"]; used=[]
    for i,(t,tg,_) in enumerate(r["deaths"]):
        ro=role[str(tg)]; tot[ro]+=1
        nx=min([d[0] for d in r["deaths"] if d[1]==tg and d[0]>t],default=9e9)
        x=[a for a in r["res"] if a[2]==tg and t<=a[0]<nx]
        if x:
            a=x[0]; delay[ro].append((a[0]-t)/1000); by[(ro,a[3])]+=1; used.append(a[0]); spells[(a[3],r["spec"].get(str(a[1])),role.get(str(a[1])))]+=1
            if nx<9e9: surv.append((ro,(nx-a[0])/1000))
            later=[d for d in r["deaths"] if t<d[0]<=a[0]]
            combo[(ro,"others died meanwhile",len(later))]+=1
        else: nor[ro]+=1
print("runs",len(L),"deaths",dict(tot),"raised",{k:len(v) for k,v in delay.items()})
for k,v in delay.items(): v.sort(); print(k,"delay s median",round(median(v),1),[round(x,1) for x in v])
print(sorted(spells.items(),key=lambda x:-x[1])); print("died again after s",surv); print(combo)
for r in L:
    for t,tg,_ in r["deaths"]:
        if r["role"][str(tg)]=="tanks": print(r["key"],r["code"],r["fight"],"tank death",t/1000,"deaths",[(d[0]/1000,r["role"][str(d[1])],r["spec"][str(d[1])]) for d in r["deaths"] if abs(d[0]-t)<60000],"res",[(a[0]/1000,r["role"].get(str(a[2])),a[3]) for a in r["res"] if -30000<a[0]-t<90000],[a[0]//1000 for a in r["res"]])
OUT_OF_COMBAT={212048,212056,212036,2008,7328,2006,50769,115178,361227}
over=0; mx=C.Counter()
for r in L:
    b=[a for a in r["res"] if a[3] not in OUT_OF_COMBAT]; mx[len(b)]+=1
    over+=sum(i+1>1+a[0]//600000 for i,a in enumerate(b))
print("battle resurrections per run",dict(mx),"beyond 1 + one every 10 min:",over)
