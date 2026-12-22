import json,collections,sys,math,bisect
sys.path.insert(0, '.')
from load import kind,tank_of
for k in sorted(json.load(open(sys.argv[1])),key=lambda k:k['level']):
    pos=collections.defaultdict(list)
    for v in k['ev'].values():
        for e in v:
            if 'x' in e and e.get('resourceActor'):
                a=(e['sourceID'],e.get('sourceInstance',0)) if e['resourceActor']==1 else (e.get('targetID'),e.get('targetInstance',0))
                pos[a].append((e['t'],e['y']/100,-e['x']/100))
    for v in pos.values(): v.sort()
    def at(a,t,tol=2.5):
        v=pos.get(a) or []
        i=bisect.bisect_left(v,(t,)); c=[x for x in v[max(0,i-1):i+1] if abs(x[0]-t)<=tol]
        return min(c,key=lambda x:abs(x[0]-t))[1:] if c else None
    B=next(a for a in pos if kind(k,a[0])=='boss')
    print('\n+%d'%k['level'])
    print('  tank:',' '.join('%d(%.0f,%.0f)'%(t,*at((int(tank_of(k)),0),t)) for t in range(-35,75,5) if at((int(tank_of(k)),0),t)))
    print('  boss:',' '.join('%d(%.0f,%.0f)'%(t,*at(B,t,4)) for t in range(0,75,5) if at(B,t,4)))
    for a in pos:
        if kind(k,a[0]) in (None,'boss'): continue
        r=[]
        for t in range(-35,95,5):
            p=at(a,t); b=at(B,t,4)
            if p: r.append('%d:%s'%(t,'%.0f'%math.dist(p,b) if b and t>=0 else '(%.0f,%.0f)'%p))
        print('  %s%d'%(kind(k,a[0]),a[1]),' '.join(r))
