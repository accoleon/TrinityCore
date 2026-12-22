"""torment.py WORKDIR : each Glacial Torment 1235549 on a member at Sentinel of Winter: seconds it runs, hits, and how it ends, logs beside ours."""
import collections as C,json,statistics as S,sys
from table import R,O
for side,L in(('log',R),('ours',O)):
    runs=C.defaultdict(list); ends=C.Counter(); m=C.Counter()
    for x in L:
        if x['boss']!='Sentinel of Winter': continue
        lo,hi=x['alive'][0]; m[x['spec']]+=(hi-lo)/60
        t=[(e[0],100*e[3]/max(e[5],1)) for e in x['taken'] if e[2]==1235549 and lo<=e[0]<=hi]; cur=[]
        for a in t:
            if cur and a[0]-cur[-1][0]>4: runs[x['spec']].append(cur); cur=[]
            cur.append(a)
        if cur: runs[x['spec']].append(cur)
        if side=='ours':
            for q in x['ev']:
                if q[1]=='dispel.ended' and '1235549' in q[2]: d=json.loads(q[2]); ends[x['spec'],str({k:v for k,v in d.items() if k in('how','why','end','reason')})]+=1
    for s,v in sorted(runs.items()): print(side,s,'per min',round(len(v)/m[s],2),'hits each',round(S.mean(len(a) for a in v),1),'max',max(len(a) for a in v),'% a hit',round(S.median(b[1] for a in v for b in a),1),'seconds',round(S.median(a[-1][0]-a[0][0] for a in v),1))
    if ends: print(dict(ends))
