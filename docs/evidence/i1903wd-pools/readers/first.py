import pickle,glob,collections,statistics as S
F=[]
for f in glob.glob('logs/*.pkl'):
    d=pickle.load(open(f,'rb')); act=d['actors']; first={}; rs={}
    for e in d['DamageDone']:
        k=(e.get('targetID'),e.get('targetInstance',0)); first[k]=min(first.get(k,9e9),e['t'])
    for e in d['DamageTaken']:
        k=(e.get('sourceID'),e.get('sourceInstance',0)); first[k]=min(first.get(k,9e9),e['t'])
        if e.get('abilityGameID')==1297699: rs[k]=min(rs.get(k,9e9),e['t'])
    F+=[rs[k]-first[k] for k in rs]
F.sort(); print('first Rotten Supplies after the creature joined',len(F),[round(x,1) for x in F[:25]],S.quantiles(F,n=10))
