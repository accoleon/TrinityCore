"""off.py: single-target casts of 0..31 not at the Spirit, by the member's assist target at that moment, and target.reach within 0.5 s before; distance member-Spirit"""
from common import *
O=pickle.load(open('gh.pkl','rb')); 
from tg import ST
Z=C.defaultdict(C.Counter); D=C.defaultdict(list)
for n,P in O.items():
    k=next((x[6] for x in sorted(P['hits'],key=lambda x:x[0]) if x[5]==SPIRIT and x[0]>-15),None)
    dead=min(31,next((x[0] for x in P['hits'] if x[6]==k and x[7]),99))
    for m in ST:
        E=sorted(((t,d) for t,mm,kk,d in P['other'] if mm==m and kk=='target.assist' and d.get('what')in('attack','drop')),key=lambda x:x[0])
        RR=[(t,d) for t,mm,kk,d in P['other'] if mm==m and kk=='target.reach']
        for t,mm,s,te,*_ in P['casts']:
            if mm==m and s in ST[m] and 0<=t<dead and te!=SPIRIT:
                cur=[d for a,d in E if a<=t+.02]; c=cur[-1].get('entry') if cur and cur[-1]['what']=='attack' else 0
                rr=[(t-a,d.get('entry')) for a,d in RR if -0.02<=t-a<1]
                Z[m]['tgt '+('Spirit' if c==SPIRIT else 'same' if c==te else 'other'),'reach' if any(e==te for _,e in rr) else '-']+=1
for m in Z: print(m,Z[m].most_common())
