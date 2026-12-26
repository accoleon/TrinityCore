import pickle,collections as C
from log import q,key,REFS
A=C.defaultdict(list)
for x in REFS:
    d=pickle.load(open(f'log-{x}.pkl','rb')); T=d['T']; act=d['act']; fs=lambda e:(e['timestamp']-d['zero'])/1000
    gid=lambda i:(act.get(i) or {}).get('gameID')
    b=sorted((fs(e),key(e,'source')) for e in T['Casts','Enemies'] if e.get('abilityGameID')==1241214 and e['type']=='begincast')
    A['begin gap of two casters']+=[y[0]-z[0] for z,y in zip(b,b[1:]) if y[1]!=z[1] and y[0]-z[0]<30]
    f={}
    for e in T['DamageDone','Friendlies']:
        if gid(e.get('targetID'))==241814: f.setdefault(key(e,'target'),fs(e))
    fb={}
    for t,s in b: fb.setdefault(s,t)
    A['first begin after first damage']+=[fb[s]-f[s] for s in fb if s in f]
    A['kick to next begin']+=[]
for k,v in A.items(): print(k,q(v),'<3 s %.2f'%(sum(z<3 for z in v)/max(1,len(v))))
