import pickle,collections
X=pickle.load(open('norm.pkl','rb')); O=pickle.load(open('ref24.pkl','rb'))
from plan import role
C=collections.Counter(); D=collections.Counter()
S={}
for o in O:
    a=o['a']; nm=o['spec']; iv=collections.defaultdict(list); op={}
    for e in o['ev']['Buffs/F']:
        t=(e['timestamp']-a)/1000; k=(e.get('targetID'),e['abilityGameID'])
        if e['type']=='applybuff': op[k]=t
        elif e['type']=='removebuff': iv[k].append((op.pop(k,-30),t))
    for k,t in op.items(): iv[k].append((t,999))
    seen=set()
    for e in o['ev']['DamageTaken/F']:
        if e['abilityGameID']!=1234846 or e.get('hitType')!=10: continue
        t=(e['timestamp']-a)/1000; m=nm[e['targetID']]
        D[m]+=1
        for (tg,s),v in iv.items():
            if tg==e['targetID'] and any(x-.05<=t<=y+.05 for x,y in v):
                # uptime
                up=sum(min(y,o['b']/1000-a/1000)-max(x,0) for x,y in v if y>0)
                C[m,s]+=1; S.setdefault((m,s),[]).append(up)
import statistics
print(D)
for (m,s),n in C.most_common(400):
    u=statistics.mean(S[m,s])
    if n>=D[m]*.5 and u<90: print(m,s,n,'of',D[m],'uptime s',round(u))
for q in X:
    if q['src']=='log': print(q['id'],'AMS casts',[round(c['t'],1) for c in q['cast'] if c['s']==48707],'AMZ',[round(c['t'],1) for c in q['cast'] if c['s']==51052])
    else: print(q['id'],'AMS',[round(t,1) for t,n,fe,ty,d in q['raw']['ev'] if (fe,ty)==('rotation','cast_verified') and d['spell']==48707 and t>-30],'soaks Blood',[round(t,1) for t,n,fe,ty,d in q['raw']['ev'] if (fe,ty)==('controller','order') and d.get('kind')=='soak' and d['state']=='landed' and role(d['bot'])=='Blood'],'applied',sum(1 for x in q['A'] if x[1]=='Blood' and x[2]==1))
