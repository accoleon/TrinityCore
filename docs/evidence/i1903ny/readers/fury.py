import pickle,glob
for p in sorted(glob.glob('/tmp/ny-pk/**/*.pkl',recursive=True)):
    D=pickle.load(open(p,'rb')); A=D['actors']; g=lambda i:(A.get(i) or {}).get('gameID')
    ev=[]
    for e in D['BuffsE']:
        if e['abilityGameID'] in(1243002,) and g(e.get('targetID'))==246404: ev.append((e['timestamp'],e['type'][:5]))
    ca=[(e['timestamp'],{1242860:'Maul',1243011:'FURY'}.get(e['abilityGameID'])) for e in D['CastsE'] if g(e.get('sourceID'))==246404 and (e['abilityGameID'],e['type']) in((1242860,'begincast'),(1243011,'cast'))]
    if not ca: continue
    en=sorted((e['timestamp'],'E%d'%e['classResources'][0]['amount']) for k in('CastsE','DamageTakenE','DamageTakenF') for e in D[k] if e.get('classResources') and ((e.get('resourceActor')==1 and g(e.get('sourceID'))==246404) or (e.get('resourceActor')==2 and g(e.get('targetID'))==246404)))
    t0=ca[0][0]-5000
    # energy: zeros start and first 100
    z=[];last=None
    for t,v in en:
        n=int(v[1:])
        if last is not None and ((last>=90 and n<10) or (n>=100 and last<100)): z.append((round((t-t0)/1000,1),v))
        last=n
    print(p.split('/')[-1],'aura',[(round((t-t0)/1000,1),y) for t,y in ev],'casts',[(round((t-t0)/1000,1),y) for t,y in ca],'energy',z)
