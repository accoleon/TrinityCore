import pickle,collections as C
D={'qr':'/home/accoleon/wowmidnight-runtime/evidence/i1903qr/work/p','qf':'/tmp/qw/qf/p'}
for s in D:
  for k in ('aa','ab','ac','ad','ba','bb','bc','bd'):
    P=pickle.load(open(f'{D[s]}/{k}.pkl','rb'))
    for g,w in P['mem'].items():
        w=w[:4]
        ts=[e for e in P['ev'] if e[1]==g and e[2]=='owner' and e[3]=='claim' and e[4].get('owner')=='hazard' and e[4].get('in_combat') is False]
        run=[]
        for e in ts+[None]:
            if e and run and e[0]-run[-1][0]<1.5: run.append(e);continue
            if len(run)>=6 and max(abs(run[0][5]-x[5])+abs(run[0][6]-x[6]) for x in run)<8: print(s,k,w,'%.0f-%.0f'%(run[0][0],run[-1][0]),'n',len(run),'at',(round(run[0][5]),round(run[0][6])))
            run=[e]
