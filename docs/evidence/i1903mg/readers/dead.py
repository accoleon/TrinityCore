"""dead.py: after a dealer's target died: seconds until its next target, and until its next cast; what it did between"""
import sys;sys.argv=['x']
from cause import *
r,o=pickle.load(open('gaps.pkl','rb')); G=C.defaultdict(list); W=C.Counter(); ch=C.Counter(); T=C.Counter()
for x in o:
    if x['spec']=='Subtlety' or x['alive']<5 or not(x['sec']=='trash' or x['sec'][0]=='g'): continue
    dps=x['dmg']/x['alive']/1e6; E=[(t,json.loads(p)) for t,k,p,_,_ in x['ev'] if k=='target.assist']; cs=causes(x)
    for i,(t,d) in enumerate(E):
        if d['what']=='drop' and ('died' in d.get('reason','') or 'gone from' in d.get('reason','')) and x['lo']<=t<=x['hi']:
            n=next((u for u,e in E[i+1:] if e['what']=='attack'),None); 
            if n is None: n=x['hi']
            G[x['spec']].append(n-t); 
            idle=sum(max(0,min(q,n)-max(p,t)) for p,q in x['gaps']); W[x['spec']]+=idle*dps; T[x['spec']]+=idle
            w4=sum(max(0,min(q,t+4)-max(p,t)) for p,q in x['gaps']); W['4s '+x['spec']]+=w4*dps
            for k,s,a in cs:
                if t-.5<=a<=t+4: ch[k]+=s*dps
for s,v in G.items():
    v.sort(); print(s,len(v),'median %.2f p75 %.2f p90 %.1f; >1 s: %d'%(v[len(v)//2],v[len(v)*3//4],v[len(v)*9//10],sum(q>1 for q in v)),'idle until next target %.0f s %.0f M; 4 s after %.0f M'%(T[s],W[s],W['4s '+s]))
print(ch.most_common(14))
