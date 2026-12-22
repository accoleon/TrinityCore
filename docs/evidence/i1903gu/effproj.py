"""Immobile pairs of party run 1: two Starvation Effigies alive at once while the tank stands within 8 yd (9.5 with reach) of one and not of
the other. The rule's pairs are 8-14 yd apart: with the tank between them both are within 7 yd."""
import sys; sys.path.insert(0,'/tmp/gu')
from lib import *
R=[r for r in pickle.load(open('/tmp/gu/dist.pkl','rb')) if r['e']==245567]
S={0:C.Counter(),1:C.Counter()}; n=0
for i,a in enumerate(R):
    for b in R[i+1:]:
        if a['p']!=b['p']: continue
        lo,hi=max(a['first'],b['first']),min(a['end'],b['end'])
        if hi-lo<2: continue
        pa=next((s for s in a['ser'] if s),None); pb=next((s for s in b['ser'] if s),None)
        if not pa or not pb: continue
        yd=math.hypot(pa[1]-pb[1],pa[2]-pb[2]); one=both=sec=0
        for t in range(int(hi-lo)):
            u=a['ser'][min(len(a['ser'])-1,int(lo-a['first'])+t)]
            if not u: continue
            da=math.hypot(pa[1]-u[3],pa[2]-u[4]); db=math.hypot(pb[1]-u[3],pb[2]-u[4]); sec+=1; both+=max(da,db)<=9.5; one+=min(da,db)<=9.5<max(da,db)
        if one<2: continue
        n+=1; c=S[n%2]; k='8-14 yd' if yd<=14 else 'wider'; c[k+' pairs']+=1; c[k+' s alive together']+=sec; c[k+' s one of two']+=one; c[k+' s both']+=both
for h,name in((1,'tuning'),(0,'judging')): print(name,dict(S[h]))
