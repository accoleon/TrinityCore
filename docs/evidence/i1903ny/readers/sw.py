import pickle,glob
from collections import Counter
for p in sorted(glob.glob('/tmp/ny-pk/**/*.pkl',recursive=True)):
    D=pickle.load(open(p,'rb'));A=D['actors'];g=lambda i:(A.get(i) or {}).get('gameID')
    sw=[e['timestamp'] for e in D['DamageTakenF'] if e['abilityGameID']==1 and g(e.get('sourceID'))==241812]
    ev=[(e['timestamp'],{1235072:'rm',1235075:'rm',1235076:'rm',1234233:'Sp',1235125:'B',1234681:'B',1235129:'SL',1234021:'SL'}[e['abilityGameID']]) for e in D['CastsE'] if g(e.get('sourceID'))==241812 and e['abilityGameID'] in(1235072,1235075,1235076,1234233,1235125,1234681,1235129,1234021) and (e['type']=='begincast' or e['abilityGameID']==1234233)]
    out={}
    for k,hi in (('rm',5),('Sp',12),('B',6),('SL',7)):
        c=Counter()
        for t,n in ev:
            if n==k:
                for s in sw:
                    d=(s-t)/1000
                    if -1.5<=d<hi: c[int((d+10)*2)/2-10]+=1
        out[k]=dict(sorted(c.items()))
    print(p.split('/')[-1],{k:sum(n==k for _,n in ev) for k in out}); [print('    ',k,v) for k,v in out.items()]
