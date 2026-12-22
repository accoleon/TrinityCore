"""joins.py RUN.. - every trash fight of 20 s and more by the most creatures alive for 5 s: fights, with a death, wiped (3+ dead); joined fights apart"""
import sys; from lib import *
for n in sys.argv[1:]:
    P=load(n)
    for lv in(20,24):
        T=C.defaultdict(lambda:[0,0,0,0])
        for s,p in P.items():
            if p['level']!=lv: continue
            G=grid(p,p['end']); a=G['act']; d=[t for t,k,K,x in p['rows'] if K=='death.died']; j=[t for t,k,K,x in p['rows'] if K=='pull.leftover' and x['result']=='joined']
            seg=[]; 
            for x in a:
                if seg and x-seg[-1][-1]<=4: seg[-1].append(x)
                else: seg.append([x])
            for g in seg:
                # a fight split at each joining
                cut=[t for t in j if g[0]<t<g[-1]]; b=[g[0]]+cut+[g[-1]+1]
                for i,(u,v) in enumerate(zip(b,b[1:])):
                    q=sorted((len(G['A'][x]) for x in g if u<=x<v),reverse=True)
                    if len(q)<10: continue
                    m=q[4]; k=('joined' if i else 'first',min(m,16) if m>7 else 7); T[k][0]+=1; z=sum(u<=t<v for t in d); T[k][1]+=z>0; T[k][2]+=z>=3; T[k][3]+=z
        print(f'{n} +{lv}: kind, most alive (7 = up to 7, 16 = 16+): fights / with a death / 3+ dead / deaths |',' | '.join(f'{k[0]} {k[1]}: '+'/'.join(map(str,v)) for k,v in sorted(T.items())))
