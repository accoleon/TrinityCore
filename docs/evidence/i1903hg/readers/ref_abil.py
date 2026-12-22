import json,glob,collections,statistics,math,sys
S={1240280:'Pulverize',1241464:'Tomb tick',1239871:'Cryo hit',1296519:'Rumbling',1252825:'Harsh Winds',1309964:'Harsh Winter',1265400:'Frostbite',1:'Melee'}
E0=(241869,241872,241874,241876,241911,250478)
for f in sorted(glob.glob('../ref/ref_*.json')):
    d=json.load(open(f)); act={a['id']:a for a in d['actors']}; t0=d['t0']
    sub={a['id']:a['subType'] for a in d['actors'] if a['type']=='Player'}
    gid=lambda i:act.get(i,{}).get('gameID')
    ev=sorted(d['events'],key=lambda e:e['timestamp'])
    # positions of players over time
    pos=collections.defaultdict(list); npos=collections.defaultdict(list)
    for e in ev:
        if e.get('x') is None: continue
        who=e['sourceID'] if e.get('resourceActor')==1 else e.get('targetID')
        inst=e.get('sourceInstance',1) if e.get('resourceActor')==1 else e.get('targetInstance',1)
        if who in sub: pos[who].append((e['timestamp'],e['x']/100,e['y']/100,e.get('hitPoints'),e.get('maxHitPoints')))
        else: npos[(who,inst)].append((e['timestamp'],e['x']/100,e['y']/100))
    def near(L,t):
        return min(L,key=lambda r:abs(r[0]-t)) if L else None
    tanks=collections.Counter(e['targetID'] for e in ev if e['dt']=='DamageTakenF' and e['abilityGameID']==1 and gid(e['sourceID']) in E0); tank=tanks.most_common(1)[0][0]
    print(f"##### +{d['level']} players {[(k,sub[k]) for k in pos if k in sub]} tank {tank}")
    # damage taken
    D=collections.defaultdict(lambda:[0,0,0]); 
    for e in ev:
        if e['dt']=='DamageTakenF' and gid(e['sourceID']) in E0 or e['dt']=='DamageTakenF' and e['abilityGameID'] in S and e['abilityGameID']!=1:
            r='tank' if e['targetID']==tank else 'other'; k=(S.get(e['abilityGameID'],e['abilityGameID']),r)
            D[k][0]+=1; D[k][1]+=e.get('amount',0); D[k][2]+=e.get('amount',0)+e.get('absorbed',0)
    print('  taken:',' | '.join(f"{k[0]}/{k[1]} {v[0]}x {v[1]/1e6:.1f}M (+abs {v[2]/1e6:.1f}M)" for k,v in sorted(D.items(),key=lambda x:-x[1][2])))
    # enemy casts
    C=collections.Counter((gid(e['sourceID']),e['abilityGameID'],e['type']) for e in ev if e['dt']=='CastsE' and gid(e['sourceID']) in E0)
    print('  enemy casts:',{f"{k[0]}:{k[1]}:{k[2]}":v for k,v in C.items() if k[1]!=1})
    I=collections.Counter((e.get('extraAbilityGameID'),e['abilityGameID'],sub.get(e['sourceID'])) for e in ev if e['dt']=='InterruptsF'); print('  interrupts:',dict(I))
    # Pulverize
    beg=[e for e in ev if e['dt']=='CastsE' and e['abilityGameID']==1240280]
    for e in beg:
        if e['type']!='begincast': continue
        a=(e['sourceID'],e.get('sourceInstance',1)); t=e['timestamp']
        fin=[x for x in beg if x['type']=='cast' and (x['sourceID'],x.get('sourceInstance',1))==a and 0<x['timestamp']-t<6000]
        te=fin[0]['timestamp'] if fin else t+4000
        hits=[(sub[x['targetID']],'T' if x['targetID']==tank else '',x.get('amount',0)//1000,x.get('absorbed',0)//1000) for x in ev if x['dt']=='DamageTakenF' and x['abilityGameID']==1240280 and abs(x['timestamp']-te)<1500]
        n0=near(npos[a],t); n1=near(npos[a],te)
        ds=lambda tt,n:[(sub[p][:4]+('T' if p==tank else ''),round(math.dist(near(pos[p],tt)[1:3],n[1:3]))) for p in pos] if n else None
        tomb=[(sub[x['targetID']],round((x['timestamp']-t)/1000,1)) for x in ev if x['dt']=='DebuffsF' and x['abilityGameID']==1241464 and x['type']=='applydebuff' and -12000<x['timestamp']-t<4000]
        print(f"   Pulverize {(t-t0)/1000:.0f} done {bool(fin)} hits {hits} dist begin {ds(t,n0)} end {ds(te,n1)} avatar moved {None if not n0 else round(math.dist(n0[1:3],n1[1:3]))} tombs {tomb}")
