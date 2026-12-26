import pickle,collections as C,statistics as S,sys
D=pickle.load(open('logs.pkl','rb')); order=['FoL','HL','WoG','SotR','J','HoW','HS','Arm','LoD','Cl']
def share(rows):
    n=len(rows); c=C.Counter(x['s'] for x in rows); return f'{n:4d} '+' '.join(f'{k}:{100*c[k]//max(n,1):2d}' for k in order if c[k])
R={i:[x for x in d['rows'] if not x['boss'] and x['n']>=4] for i,d in D.items()}
for i in R:
    r=R[i]; print('=====',i,share(r)); print(' cpm-ish; targets of heals',{s:dict(C.Counter(x['tg'] for x in r if x['s']==s)) for s in('FoL','HL','WoG','HS')})
    for lo,hi in((0,35),(35,50),(50,65),(65,80),(80,90),(90,97),(97,101)):
        b=[x for x in r if lo<=x['low']<hi]
        print(f' low {lo:2d}-{hi:3d}',share(b))
        for nm,f in(('P>=3|DP',lambda x:(x['p'] or 0)>=3 or x['dp']),('P<3 iol',lambda x:(x['p'] or 0)<3 and not x['dp'] and x['iol']),('P<3 no iol',lambda x:(x['p'] or 0)<3 and not x['dp'] and not x['iol'])):
            q=[x for x in b if f(x)]
            if len(q)>5: print('       ',nm,share(q))
A=[x for r in R.values() for x in r]
print('#### all'); 
for aw in(0,1):
  for lo,hi in((0,35),(35,50),(50,65),(65,80),(80,90),(90,97),(97,101)):
    b=[x for x in A if lo<=x['low']<hi and x['aw']==bool(aw)]
    print(f'AW{aw} low {lo:2d}-{hi:3d}',share(b))
    for nm,f in(('P>=5',lambda x:(x['p'] or 0)>=5),('P3-4|DP',lambda x:((x['p'] or 0) in(3,4)) or x['dp']),('P<3 iol',lambda x:(x['p'] or 0)<3 and not x['dp'] and x['iol']),('P<3 no iol',lambda x:(x['p'] or 0)<3 and not x['dp'] and not x['iol'])):
        q=[x for x in b if f(x)]
        if len(q)>5: print('       ',nm,share(q))
print('transition'); T=C.defaultdict(C.Counter)
for r in R.values():
    for a,b in zip(r,r[1:]):
        if b['t']-a['t']<4: T[a['s']][b['s']]+=1
for k,v in T.items(): print(k,v.most_common(8))
print('first gather 24460440'); 
for x in D['24460440']['rows']:
    if 30<=x['t']<=95: print(round(x['t'],1),x['s'],x['tg'],'thp',round(x['thp'] or -1),'tank',round(x['tank']),'low',round(x['low']),x['loww'],'P',x['p'],'IoL' if x['iol'] else '','DP' if x['dp'] else '','AW' if x['aw'] else '','HoD' if x['hod'] else '','bol' if x['bol'] else '','bof' if x['bof'] else '','bos' if x['bos'] else '',x['n'],round(x['mana'] or 0,2))
