"""whom the healer chose against who was worst off by the projection the bot itself logged (once a second), 7+ creatures"""
import pickle,collections,bisect
exec(open('/tmp/fs/spells.py').read().split("rows=coll")[0])
C=collections.Counter(); G=collections.Counter(); EX=[]; SP=collections.Counter(); PR=collections.Counter()
i=-1
for k in('dn','dj','df','dd','dg'):
    F=pickle.load(open(f'/tmp/fi/g_{k}.pkl','rb')); H=pickle.load(open(f'/tmp/fs/h_{k}.pkl','rb'))
    for f,o in zip(F,H):
        if not o: continue
        i+=1; b=O[3+i]; assert b['h']==o['h']
        if b['mx']<7: continue
        proj={}; 
        for s,fe,ty,q in o['ev']:
            if fe=='heal' and ty=='projection': proj[q['member']]=(s,q['now_pct'],q['projected_pct'],q['loss_pct'])
            elif fe=='heal' and ty=='cast' and 0<=s<len(b['alive']) and b['alive'][int(s)]>=7:
                t=q['target']; 
                if t not in proj: continue
                P={m:v for m,v in proj.items() if s-v[0]<1.1 and v[1]>0}
                P[t]=(s,q['now_pct'],q['projected_pct'],q['loss_pct'])
                w=min(P,key=lambda m:P[m][2]); sp=q['spell']; C[sp,'n']+=1
                d=P[t][2]-P[w][2]
                r=f['role'][t]+'>'+f['role'][w]
                if d>=15 and P[w][2]<60:
                    C[sp,'worse']+=1; G[r]+=1
                    if P[w][2]<=20: C[sp,'near death']+=1
                    if len(EX)<14: EX.append((k,round(s),N.get(sp,sp),t[:5],r,[round(x) for x in P[t][1:]],w[:5],[round(x) for x in P[w][1:]]))
for sp in{a for a,_ in C}: print(N.get(sp,sp),dict((b,v) for (a,b),v in C.items() if a==sp))
print('chosen role > worst role',G); print(*EX,sep='\n')
