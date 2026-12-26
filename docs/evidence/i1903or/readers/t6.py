import pickle,collections as C
order=['FoL','HL','WoG','SotR','J','HoW','HS','Arm','LoD','Cl']
def share(rows):
    n=len(rows); c=C.Counter(x['s'] for x in rows); return f'{n:4d} '+' '.join(f'{k}:{100*c[k]//max(n,1):2d}' for k in order if c[k])
D=pickle.load(open('logs.pkl','rb'))
S={i:[x for x in d['rows'] if not x['boss'] and x['n']>=5] for i,d in D.items()}
S['other five']=[x for i in D if i!='24460440' for x in S[i]]
for n in('oq','or'): S[n]=[x for k in pickle.load(open(n+'.pkl','rb')) if k['route']=='log-24460440' for x in k['rows'] if x['n']>=5 and not x['dead'] and 24<x['t']<130]
for i in('24460440','other five','oq','or'):
    print('==',i)
    for lo,hi in((0,65),(65,80),(80,101)):
        for p in((0,1,2),(3,4),(5,)):
            for iol in(1,0):
                q=[x for x in S[i] if lo<=x['low']<hi and x['p'] in p and x['iol']==bool(iol) and not x['dp']]
                if len(q)>4: print(f'  low {lo}-{hi} P{p} iol{iol}',share(q))
    q=[x for x in S[i] if x['dp']]; print('  divine purpose',share(q))
