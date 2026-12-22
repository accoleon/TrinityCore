import json,sys,statistics as s
from collections import defaultdict,Counter
rows=json.load(open(sys.argv[1])); lo=int(sys.argv[2]) if len(sys.argv)>2 else 0
rows=[r for r in rows if r['targets']>=lo]
print('parties',len({(r['arch'],r['run'],r['inst']) for r in rows}),'levels',Counter(r['lvl'] for r in rows))
T=defaultdict(Counter);W=defaultdict(Counter);D=defaultdict(list);L=defaultdict(list);H=defaultdict(list)
for r in rows:
    k=(r['entry'],r['spell'],r['ms']//500/2); T[k]['begun']+=1; T[k][r['how']]+=1
    if r.get('with_'): W[k][r['with_']]+=1; L[k].append((r['end']-r['t'])/1000)
    if r['how']=='completed': D[k].append(sum(h[3] for h in r['hits'])); H[k].append(r['healed'])
for k,c in sorted(T.items(),key=lambda x:-x[1]['begun']): print(*k,'|',*(c[x] for x in('begun','interrupted','cc','stopped','died','completed')),'|',round(s.median(L[k]),2) if L[k] else '-','|',round(s.mean(D[k])/1e3) if D[k] else '-',round(s.mean(H[k])/1e3) if H[k] else '-','|',dict(W[k]))
