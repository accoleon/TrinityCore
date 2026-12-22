"""soak.py: the Hoardmonger soak walks: who, from where, how long, idle"""
import sys;sys.argv=['x']
from cause import *
r,o=pickle.load(open('gaps.pkl','rb')); n=0; A=C.defaultdict(list); K=C.Counter()
for x in o:
    if x['sec']!='The Hoardmonger' or x['spec']=='Subtlety': continue
    cur=None
    for t,k,p,px,py in x['ev']:
        d=json.loads(p) if p[:1]=='{' else {}
        if 'soak' in k or (k=='controller.order' and 'soak' in str(d.get('kind'))): K[k,d.get('kind'),d.get('state') or d.get('what'),str(d.get('spell') or d.get('step') or d.get('reason'))[:50]]+=1
        if k=='owner.claim' and d['owner']=='soak': cur=(t,px,py,d['caller'])
        elif k=='owner.release' and cur:
            g=sum(max(0,min(q,t)-max(a,cur[0])) for a,q in x['gaps']); A[x['spec'],cur[3]].append((round(t-cur[0],1),round(g,1),round(math.hypot(px-cur[1],py-cur[2]),1) if px and cur[1] else None)); cur=None
for k,v in K.most_common(20): print(v,k)
for k,v in A.items(): print(k,len(v),'s',round(sum(a[0] for a in v)),'idle',round(sum(a[1] for a in v)),sorted(v,key=lambda a:-a[1])[:8])
print({x['alive'] and x['run'] for x in o if x['sec']=='The Hoardmonger'}.__len__())
