"""Median normal hit, critical share and critical size of the Outlaw's and the others' abilities in the crowd seconds."""
from common import *
import sys
def go(side,spec,our):
    H=C.defaultdict(lambda:[[],[]])
    for s in side:
        h,big,W=crowd(s)
        if not W: continue
        S={q for q in range(W[0][0],W[0][0]+60) }
        for p in [q for q,v in s['who'].items() if v==spec]:
            if our: rows=[(t,d['spell'],d['amount'],d['kind']!='spell',d['crit']) for t,g,f,x,y,d in s['raw']['rows'] if g==p and f=='damage.done' and d['target_entry'] and alive(s,p,t) and d['kind']!='melee' and d['kind']!='periodic']
            else: rows=[(t,a,am,tk,h_==2) for t,q,a,k,am,tk,h_,pet in s['raw']['damage'] if q==p and a!=1 and am>0 and not tk]
            for t,a,am,tk,cr in rows:
                if int(t) in S: H[a][cr].append(am)
    return H
for spec in sys.argv[1:]:
    A=go((r for r in refs() if r['level']==24),spec,0); B=go(ours(),spec,1)
    print(spec,'%-26s %6s %6s %5s | %5s %5s | %6s %6s %5s | mean ratio'%('spell','norm','ours','x','crit%','ours','crit k','ours','x'))
    for a in sorted(A,key=lambda a:-sum(map(sum,A[a]))):
        if a not in B: 
            if sum(map(sum,A[a]))>3e6: print('  only ref',a,name.get(a),len(A[a][0]),len(A[a][1]))
            continue
        n,c=A[a];m,d=B[a]
        if len(n)+len(c)<8 or len(m)+len(d)<8: continue
        md=lambda v:st.median(v)/1e3 if v else 0
        q=lambda x,y:y/x if x else 0
        print('%-32s %6.1f %6.1f %5.2f | %5.0f %5.0f | %6.1f %6.1f %5.2f | %.2f  n %d %d'%('%s %d'%(name.get(a),a),md(n),md(m),q(md(n),md(m)),100*len(c)/(len(n)+len(c)),100*len(d)/(len(m)+len(d)),md(c),md(d),q(md(c),md(d)),(sum(m)+sum(d))/len(m+d)/((sum(n)+sum(c))/len(n+c)),len(n+c),len(m+d)))
