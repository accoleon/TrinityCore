import json,collections,sys
d=json.load(open(sys.argv[1]))
for k in d['kills']:
    dur=k['duration_s']; print('==',k.get('report'),k.get('fight'),dur)
    agg=collections.defaultdict(list)
    for e in k['events']:
        if e['type']!='damage': continue
        agg[(e['source'],e['ability'])].append((e['t_s'],e.get('amount',0),e.get('target')))
    for key,a in sorted(agg.items()):
        ts=sorted(x[0] for x in a); v=0; last=-9
        for t in ts:
            if t-last>0.5: v+=1
            last=t
        print(key, 'hits',len(a),'procs/min %.1f'%(v*60/dur),'hits/min %.1f'%(len(a)*60/dur),'k/s %.1f'%(sum(x[1] for x in a)/dur/1000),'mean %.0f'%(sum(x[1] for x in a)/len(a)))
