import pickle,sys,collections as C
A=C.Counter();n7=C.Counter()
for f in sys.argv[1:]:
    for p in pickle.load(open(f,'rb')):
        if p['dur']<200: continue
        r=[(k,x) for x,s,k in p['raid'] if k!='Ascendance'];cov=[]
        for b in p['bel']:
            k=next((k for k,x in r if -12<x-b<8),None);cov.append(k or '-')
        first=next((k for k,x in r if x>30),None)
        if len(p['bel'])>=7: b=p['bel'][6];n7[first,cov[6]!='-',sum(b-.5<x<b+9 for x,_ in p['died'])]+=1
        print(p['lab'],p['party'],p['nth'],p['res'],round(p['dur']),cov,[round(b) for b in p['bel']],[f'{k}@{x:.0f}' for k,x in r])
print('first cooldown, bellow 7 covered, deaths within 9 s:',sorted(n7.items(),key=str))
