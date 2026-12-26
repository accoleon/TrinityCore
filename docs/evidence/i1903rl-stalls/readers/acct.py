import json,sys
for f in sys.argv[1:]:
    d=json.load(open(f'{f}/report.json')); s=list(d['sets'].values())[0]; logs=d['logs']
    print('| key | route | log | end | seconds: fight / walk / draw / wait / after a death | out | log out | out ratio | fight | log fight | largest parts, ours-log s |')
    for k in s['keys']:
        L=logs[k['log']]; lp=L.get('places') or L.get('side',{}).get('places')
        lo=sum(p['out_of_combat'] for p in lp); ls=sum(p['seconds'] for p in lp)
        c=k['classes']; o=sum(v for a,v in c.items() if a!='fight')
        op={p['place']:p for p in k['places']}
        diff=[]
        for p in lp:
            q=op.get(p['place'])
            if q: diff.append((q['seconds']-p['seconds'],p['place'],q['out_of_combat']-p['out_of_combat']))
        diff.sort(reverse=True)
        print(k['key'],k['route'],k['log'],round(k['end']),c,'out',o,'log',round(lo),'%.2f'%(o/lo),'fight',c['fight'],'log',round(ls-lo),'|',', '.join('%s %+.0f (out %+.0f)'%(b,a,x) for a,b,x in diff[:5]))
