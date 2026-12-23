import pickle,glob
F=[];P=[]
for p in sorted(glob.glob('/tmp/ny-pk/**/*.pkl',recursive=True)):
    D=pickle.load(open(p,'rb'));A=D['actors'];g=lambda i:(A.get(i) or {}).get('gameID')
    sw=[(e['timestamp'],e.get('unmitigatedAmount') or 0) for e in D['DamageTakenF'] if e['abilityGameID']==1 and g(e.get('sourceID'))==241812]
    pl=[e['timestamp'] for e in D['CastsE'] if e['abilityGameID'] in(1235072,1235075,1235076) and e['type']=='begincast']
    for e in D['CastsE']:
        if g(e.get('sourceID'))!=241812: continue
        t=e['timestamp']
        if e['abilityGameID']==1234233 and e['type']=='cast':
            n=[((x-t)/1000,a) for x,a in sw if x>t+100][:3]; F.append((round(n[0][0],2),round(n[0][1]/1e3),round(n[1][0],2),round(n[1][1]/1e3),any(t<x<t+13000 for x in pl))) if len(n)>2 else 0
        if e['abilityGameID'] in(1235072,1235075,1235076) and e['type']=='begincast':
            n=[((x-t)/1000,a) for x,a in sw if x>t+100][:3]; P.append((round(n[0][0],2),round(n[0][1]/1e3),round(n[1][0],2),round(n[1][1]/1e3)))
print(sorted(F));print(sorted(P))
