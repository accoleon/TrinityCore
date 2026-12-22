from cmp import *
R,meta=norm_ref()
L=[x for x in R if x['run']=='26582959' and x['role']!='tank']
for x in L:
    e=x['r']; t0=e['t0']-300
    pre=collections.Counter()
    for q in e['dmg']:
        if t0-4700<=q['timestamp']<t0: pre[q.get('abilityGameID')]+=q.get('amount',0)/x['M']
    f=[q for q in e['dmg'] if q['timestamp']>=t0 and q.get('maxHitPoints')]
    rip=any(h['timestamp']>=t0-3500 and h['timestamp']<=t0+300 and h.get('abilityGameID')==61295 and h.get('tick') for h in e['heal'] if h['type']=='heal')
    print(round(x['ts']),x['spec'].split('-')[1],'health at the tick',round((f[0]['hitPoints']+f[0].get('amount',0))/f[0]['maxHitPoints'],2) if f else None,'max',round(f[0]['maxHitPoints']/x['M'],2) if f else None,'riptide',rip,'lost in 5 s before',round(sum(pre.values()),2),[(a,round(b,2)) for a,b in pre.most_common(2)])
