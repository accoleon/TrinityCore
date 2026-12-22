import json,glob,collections
N={1240280:'Pulverize',1241464:'Glacial Tomb',1239871:'Cryo Surge',1296519:'Rumbling Ward',1252825:'Harsh Winds',1265400:'Frostfang bleed',1:'melee'}
print('references: damage taken a fight second, percent of maximum health (with absorbed)')
T={}
for f in sorted(glob.glob('../ref/ref_*.json')):
    d=json.load(open(f)); act={a['id']:a for a in d['actors']}; P={a['id'] for a in d['actors'] if a['type']=='Player'}
    ev=[e for e in d['events'] if e['dt']=='DamageTakenF' and e['targetID'] in P and act.get(e['sourceID'],{}).get('type')!='Player']
    tank=collections.Counter(e['targetID'] for e in ev if e['abilityGameID']==1).most_common(1)[0][0]
    mh={}
    for e in d['events']:
        w=e.get('sourceID') if e.get('resourceActor')==1 else e.get('targetID')
        if w in P and e.get('maxHitPoints',0)>100: mh[w]=max(mh.get(w,0),e['maxHitPoints'])
    s=len({e['timestamp']//1000 for e in ev}); r=collections.Counter()
    for e in ev:
        if e['targetID'] in mh: r[N.get(e['abilityGameID'],'other spells'),'tank' if e['targetID']==tank else 'others']+=(e.get('amount',0)+e.get('absorbed',0))/mh[e['targetID']]*100/s
    T[d['level']]=(r,s)
print(f"{'':28}"+''.join(f"{'+'+str(l):>9}" for l in T)); print(f"{'fight s':28}"+''.join(f"{s:9}" for r,s in T.values()))
for k in sorted({k for r,s in T.values() for k in r},key=str): print(f"{k[0]+' / '+k[1]:28}"+''.join(f"{r[k]:9.2f}" for r,s in T.values()))
