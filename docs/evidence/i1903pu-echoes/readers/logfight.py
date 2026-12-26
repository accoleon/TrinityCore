"""The logged Nalorakk fights: Echo drops, places at each Onslaught hit, slashes. logfight.py logs.json"""
import json,sys,math,collections as C,bisect
L=json.load(open(sys.argv[1]))
for run,r in L.items():
    T=lambda e:(e['timestamp']-r['t0'])/1000; act={a['id']:a for a in r['meta']['masterData']['actors']}
    P=[e for k in('taken','casts') for e in r[k] if 'x' in e]
    pos=C.defaultdict(list)
    for e in P:
        w=e['sourceID'] if e.get('resourceActor')==1 else e['targetID']
        pos[w].append((T(e),e['y']/100,-e['x']/100))
    for v in pos.values(): v.sort()
    def at(w,t):
        v=pos[w]; i=bisect.bisect(v,(t,)); c=[x for x in v[max(0,i-1):i+1]]
        return min(c,key=lambda x:abs(x[0]-t)) if c else None
    pl=set(r['meta']['fights'][0]['friendlyPlayers']); cls={i:act[i]['subType'][:5] for i in pl}
    on=[T(e) for e in r['ecasts'] if e['abilityGameID']==1297792]
    hits=C.defaultdict(list)
    print('=====',run,'+%d'%r['level'],'onslaught events',[ (round(T(e),1),e['type']) for e in r['ecasts'] if e['abilityGameID'] in(1297792,)][:12])
    echo={}
    for e in r['ecasts']:
        if e['abilityGameID']==1242976 and 'x' in e: echo.setdefault((e['sourceID'],e.get('sourceInstance',1)),[]).append((round(T(e),1),e['y']/100,-e['x']/100,e['type'],e.get('resourceActor')))
    drops=[]
    for e in r['debuffs']:
        if e['abilityGameID']==1242869 and e['type']=='removedebuff':
            p=at(e['targetID'],T(e)); drops.append((round(T(e),1),round(p[1],1),round(p[2],1),cls[e['targetID']],round(p[0]-T(e),1)))
    print(' drops',len(drops)); 
    sl=[(round(T(e),1),cls[e['targetID']],e['type'],e.get('stack')) for e in r['debuffs'] if e['abilityGameID']==1255577]
    print(' slash debuff',[s for s in sl if s[2]!='removedebuff'])
    print(' slash hits',len([1 for e in r['taken'] if e['abilityGameID']==1255577]), C.Counter(cls[e['targetID']] for e in r['taken'] if e['abilityGameID']==1255577))
    g=[]
    for e in r['taken']:
        if e['abilityGameID']==1297793 and e['targetID'] in pl:
            if not g or T(e)-g[-1][0]>5: g.append((T(e),[]))
            g[-1][1].append(e)
    boss=[(T(e),e['y']/100,-e['x']/100) for e in r['ecasts'] if act.get(e['sourceID'],{}).get('gameID')==246404 and 'x' in e and e.get('resourceActor')==1]
    for t,es in g:
        ds=[d for d in drops if d[0]<t and t-d[0]<95]
        first={}
        for e in es: first.setdefault(e['targetID'],e)
        pp={cls[w]:(round(e['y']/100,1),round(-e['x']/100,1)) for w,e in first.items() if 'y' in e}
        if not pp: print(' no places',t); continue
        cx=sum(p[0] for p in pp.values())/len(pp); cy=sum(p[1] for p in pp.values())/len(pp)
        b=min(boss,key=lambda x:abs(x[0]-t)) if boss else None
        nd=sorted(round(min(math.dist(d[1:3],p) for p in pp.values()),1) for d in ds)
        print(' onsl %.1f boss %s centre (%.1f,%.1f) party'%(t,b and tuple(round(x,1) for x in b),cx,cy),pp,'echo to nearest member',nd[:6],'|', 'boss-centre %.1f'%math.dist(b[1:],(cx,cy)) if b else '')
        print('     drops of the last maul',[(d[1],d[2],d[3],'%.0f to boss'%math.dist(d[1:3],b[1:])) for d in ds if t-d[0]<20])
