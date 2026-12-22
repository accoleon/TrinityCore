import json,sys
from collections import defaultdict,Counter
d=json.load(open(sys.argv[1])); rows=d['rows']
sel={'+24':[r for r in rows if r['run']=='26582959'],'+18..25':[r for r in rows if (r['level'] or 0)>=18]}
allint={(r['entry'],r['spell']) for r in rows if r['how']=='interrupted'}
allst={(r['entry'],r['spell']) for r in rows if r['how']=='stopped' and r.get('with_')}
for lab,rs in sel.items():
    print('==',lab,'runs',len({r['run'] for r in rs}))
    T=defaultdict(Counter); W=defaultdict(Counter); D=defaultdict(list); L=defaultdict(list); n={}
    for r in rs:
        k=(r['entry'],r['spell']); n[k]=(r['npc'],r['name'],r['cast_s'])
        T[k]['begun']+=1; T[k][r['how'] if not(r['how']=='stopped' and r.get('with_')) else 'cc']+=1
        if r.get('with_name'): W[k][r['with_name']]+=1; L[k].append(r['end']-r['t'])
        if r['how']=='completed': D[k].append(r['net'])
    print('entry spell npc/ability cast_s | begun int cc stopped? died done | how late | mean net dmg | with')
    for k,c in sorted(T.items(),key=lambda x:-x[1]['begun']):
        import statistics as s
        print(*k,f"{n[k][0]} / {n[k][1]}",round(n[k][2] or 0,1),'|',c['begun'],c['interrupted'],c['cc'],c['stopped'],c['died'],c['completed'],'|',round(s.median(L[k]),2) if L[k] else '-','|',round(s.mean(D[k])/1e3) if D[k] else '-','k |','INT' if k in allint else 'cc' if k in allst else 'never',dict(W[k].most_common(8)))
