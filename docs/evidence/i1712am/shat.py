import json, sys, statistics, collections
d=json.load(open(sys.argv[1])); src=sys.argv[2]
ev=[e for e in d['kills'][0]['events'] if e['source']==src]
il=[e for e in ev if e['ability']==228598 and e['type']=='damage']
sh=[e for e in ev if e['ability']==1246949 and e['type']=='damage']
used=set(); prim=[]; spl=[]
for e in il:
    for i,s in enumerate(sh):
        if i in used or abs(s['t_s']-e['t_s'])>0.06: continue
        used.add(i)
        (prim if s['target']==e['target'] else spl).append(s['amount'])
other=[s for i,s in enumerate(sh) if i not in used]
dur=d['kills'][0]['duration_s']
print(src,'IL hits',len(il),'shatter events',len(sh))
print(' IL-linked primary n=%d mean=%.0f k/s=%.1f' % (len(prim), statistics.mean(prim), sum(prim)/dur/1e3))
print(' IL-linked splash  n=%d mean=%.0f k/s=%.1f' % (len(spl), statistics.mean(spl), sum(spl)/dur/1e3))
print(' not IL-linked     n=%d mean=%.0f k/s=%.1f' % (len(other), statistics.mean([s["amount"] for s in other]) if other else 0, sum(s['amount'] for s in other)/dur/1e3))
