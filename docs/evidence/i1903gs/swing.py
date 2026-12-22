"""Swing intervals of the Outlaw's two hands: hands told apart by the sequence. Median interval between two swings nearer than 1 s, per hand."""
from common import *
K=pickle.load(open('all24.pkl','rb'))
for i,k in K.items():
    g=[q for q,v in k['members'].items() if v=='Outlaw'][0]; H=C.defaultdict(list)
    for t,q,f,x,y,d in k['rows']:
        if q==g and f=='damage.white': H[d['hand']].append(t)
    A=sorted((t,h) for h,v in H.items() for t in v)
    follow=[round(b[0]-a[0],2) for a,b in zip(A,A[1:]) if a[1]!=b[1]]
    c=C.Counter(follow)
    print(k['name'],{h:(len(v),[round(x,2) for x in st.quantiles([b-a for a,b in zip(v,v[1:]) if .1<b-a<1.5],n=10)]) for h,v in H.items()},'other hand after',c.most_common(6))
