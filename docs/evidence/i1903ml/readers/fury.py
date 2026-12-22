# per Fury (block_clear periods): dealers' victim_yd samples and idle, ours; and logs' dealers idle and distance to boss within Fury windows (1243408 hits window)
import pickle,json,collections as C,statistics as S,math,sys
sys.path.insert(0,'/home/accoleon/wowmidnight/stacks/active/i1903ml/tree/docs/evidence/i1903ml/readers')
from drops import sampler
from table import idle,yards
R,O=pickle.load(open('/home/accoleon/wowmidnight-runtime/evidence/i1903ml/work/bosses.pkl','rb'))
G=C.defaultdict(list)
for x in R+O:
    if x['boss']=='Nalorakk' and not x.get('build','').startswith('58ad'): G[x['side'],x['run'],x.get('enc')].append(x)
A=C.defaultdict(list); V=C.defaultdict(list);H=C.Counter()
for k,v in G.items():
    ts=sorted(e[0] for x in v for e in x['taken'] if e[2]==1243408); W=[]
    for t in ts:
        if W and t-W[-1][1]<12: W[-1][1]=t
        else: W.append([t,t])
    for x in v:
        g=idle(x['casts'],x['alive']);a=x['alive'][0]
        bf=sampler(x['bpos']) if k[0]=='log' else None; f=sampler(x['pos'])
        for lo,hi in W:
            lo-=1.5
            if hi-lo<4 or lo<a[0] or hi>a[1]: continue
            A[k[0],x['spec']].append((hi-lo,sum(max(0,min(q,hi)-max(p,lo)) for p,q in g),sum(1 for e in x['taken'] if e[2]==1243408 and lo<=e[0]<=hi),yards(x,lo,hi)))
            if bf:
                t=lo
                while t<hi:
                    p,q=f(t),bf(t)
                    if p and q: V[k[0],x['spec']].append(math.dist(p,q))
                    t+=.5
            else:
                for t,kk,p,_,_ in x['ev']:
                    if lo<=t<=hi and '"victim_yd"' in p: V[k[0],x['spec']].append(json.loads(p)['victim_yd'])
for k in sorted(A,key=lambda k:(k[1],k[0])):
    v=A[k]; T=sum(a[0] for a in v); d=V[k]; print(k,'furies',len(v),'s each',round(T/len(v),1),'idle %',round(100*sum(a[1] for a in v)/T),'hits per fury',round(sum(a[2] for a in v)/len(v),2),'yd/s',round(sum(a[3] for a in v)/T,1),'boss yd median',d and round(S.median(d),1),'>10.5:',d and round(100*sum(q>10.5 for q in d)/len(d)),'%',len(d))
