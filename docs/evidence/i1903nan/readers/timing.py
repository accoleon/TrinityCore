import pickle,sys
for f in sys.argv[1:]:
    d=pickle.load(open(f,'rb')); T=d['T']; act=d['act']; z=d['zero']
    ids={i for i,a in act.items() if a.get('gameID')==244889}
    boss=[e['timestamp'] for e in T['DamageDone','Friendlies'] if e.get('targetID') in ids]
    p=boss[0]; r=[]
    for e in T['Casts','Enemies']:
        if e.get('sourceID') in ids and e['timestamp']>p-3000: r.append((e['timestamp'],{1296722:'Q',1309925:'V',1290205:'b'}.get(e['abilityGameID'],e['abilityGameID']),'(' if e['type']=='begincast' else ')'))
    k=sorted({(e['timestamp'],'K','') for e in T['Interrupts','Friendlies'] if e.get('targetID') in ids} | {(e['timestamp'],'k','') for e in T['Interrupts','Enemies'] if e.get('targetID') in ids})
    fl=[]
    for e in T['DamageTaken','Friendlies']:
        if e.get('abilityGameID')==1309931 and (not fl or e['timestamp']-fl[-1][0]>600): fl.append((e['timestamp'],'F',''))
    print(f[-12:-4],'len %.0f'%((boss[-1]-p)/1000),' '.join('%s%s%.1f'%(a,b,(t-p)/1000) for t,a,b in sorted(r+k+fl) if a!='b'))
