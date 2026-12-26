import pickle,collections as C,sys
order=['FoL','HL','WoG','SotR','J','HoW','HS','Arm','LoD','Cl']
def share(rows):
    n=len(rows); c=C.Counter(x['s'] for x in rows); return f'{n:4d} '+' '.join(f'{k}:{100*c[k]//max(n,1):2d}' for k in order if c[k])
for n in sys.argv[1:]:
    K=pickle.load(open(n+'.pkl','rb')); print('####',n,[(k['route'],k['dead']) for k in K if k['route']!='log-24460440'])
    A=[x for k in K for x in k['rows'] if x['n']>=4 and not x['dead'] and 24<x['t']<130]
    print(share(A),'how',C.Counter((x['s'],x['how']) for x in A)); print('targets',{s:dict(C.Counter(x['tg'] for x in A if x['s']==s)) for s in('FoL','HL','WoG','HS')})
    for aw in(0,1):
      for lo,hi in((0,35),(35,50),(50,65),(65,80),(80,90),(90,97),(97,101)):
        b=[x for x in A if lo<=x['low']<hi and x['aw']==bool(aw)]
        print(f'AW{aw} low {lo:2d}-{hi:3d}',share(b))
        for nm,f in(('P>=5',lambda x:x['p']>=5),('P3-4|DP',lambda x:x['p'] in(3,4) or x['dp']),('P<3 iol',lambda x:x['p']<3 and not x['dp'] and x['iol']),('P<3 no iol',lambda x:x['p']<3 and not x['dp'] and not x['iol'])):
            q=[x for x in b if f(x)]
            if len(q)>5: print('       ',nm,share(q))
    k=[k for k in K if k['route']=='log-24460440'][1]; print('instance',k['inst'],k['dead'])
    for x in k['rows']:
        if 35<=x['t']<=95: print(round(x['t'],1),x['s'],x['how'],x['tg'],'thp',round(x['thp'] or -1),'tank',round(x['tank']),'low',round(x['low']),x['loww'],'P',x['p'],'IoL' if x['iol'] else '','DP' if x['dp'] else '','AW' if x['aw'] else '','HoD' if x['hod'] else '','bol' if x['bol'] else '','bof' if x['bof'] else '','bos' if x['bos'] else '',x['n'],round(x['mana'],2),x['j'].get('land_in_ms',''))
