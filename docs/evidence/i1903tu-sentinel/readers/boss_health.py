import pickle,sys
from multiprocessing import Pool
def one(r):
    d=pickle.load(open(f'/tmp/i1903si/log-{r}.pkl','rb')); T=d['T']; bid=[k for k,v in d['act'].items() if v.get('gameID')==244100]
    ev=[(e['timestamp'],100*e['hitPoints']/e['maxHitPoints']) for e in T['DamageDone','Friendlies'] if e.get('targetID') in bid and e.get('maxHitPoints')]
    ev+=[(e['timestamp'],100*e['hitPoints']/e['maxHitPoints']) for e in T['Casts','Enemies'] if e.get('sourceID') in bid and e.get('maxHitPoints')]
    h=[e['timestamp'] for e in T['DamageDone','Friendlies'] if e.get('targetID') in bid]; b=min(h); ev.sort()
    f=lambda s:min(ev,key=lambda x:abs(x[0]-b-s*1000)); c=[e['timestamp'] for e in T['Casts','Enemies'] if e.get('abilityGameID')==1235623 and e['type']=='cast']
    return r,[(s,round(f(s)[1])) for s in(10,13,16,20,62)]
if __name__=='__main__':
    import pickle as p
    for r in Pool(6).imap_unordered(one,list(p.load(open('logs.pkl','rb'))),chunksize=1): print(*r)
