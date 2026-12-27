"""packs.py SET...: per set the pack's length (pack.py's bound: first blow at the Avatar to the last blow at a creature of its pack), fights still open at the set's end apart, and the rank test against the first set; deaths from the ridge to the pack's end."""
import sys,statistics as st,math,base
from pack import pack
def mw(a,b):
    r=sorted([(x,0) for x in a]+[(x,1) for x in b]);n,m=len(a),len(b);rk={};i=0
    while i<len(r):
        j=i
        while j<len(r) and r[j][0]==r[i][0]: j+=1
        for q in range(i,j): rk[q]=(i+j+1)/2
        i=j
    u=sum(rk[i] for i in range(len(r)) if r[i][1]==0)-n*(n+1)/2;z=(u-n*m/2)/math.sqrt(n*m*(n+m+1)/12);return math.erfc(abs(z)/math.sqrt(2))
ref=None
for d in sys.argv[1:]:
    v=[];av=[];op=[];deaths=0
    for S in base.keys(d):
        try: lo,hi,P,f,l,ent=pack(S)
        except Exception as e: op.append((S['label'],'no avatar'));continue
        last=max(x[0] for x in S['dealt']);end=max(b for e,a,b,x in P.values())
        deaths+=sum(1 for t,g in S['dead'] if t<=lo+end+5)
        if not S['boss'] and last-(lo+end)<6: op.append((S['label'],round(end)));continue
        v.append(end);av.append(hi-lo)
    ref=ref or v
    print(d,'fights',len(v),'pack median %.0f mean %.0f'%(st.median(v),st.mean(v)),'avatar median %.0f'%st.median(av),'open at the end',op,'deaths',deaths,'p against first %.2f'%mw(v,ref))
