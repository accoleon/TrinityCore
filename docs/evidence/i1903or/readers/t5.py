import pickle,collections as C
order=['FoL','HL','WoG','SotR','J','HoW','HS','Arm','LoD','Cl']
def share(rows):
    n=len(rows); c=C.Counter(x['s'] for x in rows); return f'{n:4d} '+' '.join(f'{k}:{100*c[k]//max(n,1):2d}' for k in order if c[k])
D=pickle.load(open('logs.pkl','rb'))
for i,d in D.items():
    r=[x for x in d['rows'] if not x['boss']]
    print(i,'tank',d['pl'][d['tk']]['spec'])
    for a,b in((1,4),(4,8),(8,12),(12,30)): 
        q=[x for x in r if a<=x['n']<b]; print('   attackers',a,b,share(q))
        q=[x for x in q if x['low']>=80 and ((x['p'] or 0)>=3 or x['dp'])]; print('          low>=80, P>=3',share(q))
    q=[x for x in r if x['t']<130 and x['n']>=4]; print('   first gather',share(q))
