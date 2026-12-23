"""holds.py: each stretch of 3 s or more out of combat with the tank standing (+20), with the holds, shelter decisions and regroup rows in it."""
import sys,pickle,json,collections as C,re
sys.path.insert(0,'/tmp/qt/docs/evidence/i1903qf/readers'); import mj,keys
tot=C.Counter()
for P in mj.load('/tmp/qt/w/p'):
    if P['lv']!=20: continue
    o=keys.build(P); cls=o['cls']; tk=next(g for g in P['mem'] if mj.role(P['mem'][g])=='tank')
    H=[]
    for e in P['ev']:
        d=e[4]
        if e[1]==tk and e[2]=='controller' and e[3]=='order' and d.get('kind')=='prep' and d.get('step')=='hold' and d.get('state') in('landed','cancelled','missed','expired','failed'):
            a=e[0]-d['age_ms']/1000; H.append((a,e[0],d['detail'],d['state'],d.get('reason')))
    R=[(e[0],e[4]) for e in P['ev'] if e[2]=='lead' and e[3]=='regroup' and e[4].get('result')=='holding']
    W=[(e[0],e[4]) for e in P['ev'] if e[1]==tk and e[2]=='shelter' and e[3]=='leave' and e[4].get('result')=='hold']
    # classify each wait/walk second not in chain
    S=C.Counter(); 
    i=0
    while i<len(cls):
        if cls[i]!='wait': i+=1; continue
        j=i
        while j<len(cls) and cls[j]=='wait': j+=1
        names=[]
        for a,b,det,st,re_ in H:
            ov=min(b,j)-max(a,i)
            if ov>0: names.append(f"{det}:{st}:{ov:.0f}")
        ws=[d['why'] for t,d in W if i-6<=t<=j]
        rs=[d['hold']+':'+re.sub(r"'(\w{4})\w*'",r"\1",d['why']) for t,d in R if i-1<=t<=j]
        ps=C.Counter(f"{e[2]}.{e[3]}:{e[4].get('step') or e[4].get('result') or ''}" for e in P['ev'] if i-1<=e[0]<=j and e[2] in('passage','boon','gate','hold','recovery','wipe'))
        if j-i>=3: print(P['s'],i,j-i,'| holds',names,'| shelter',C.Counter(ws).most_common(2),'| regroup',C.Counter(rs).most_common(3),'|',ps.most_common(4))
        i=j
