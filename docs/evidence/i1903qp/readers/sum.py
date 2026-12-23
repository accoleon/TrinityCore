import pickle,collections as C
R=pickle.load(open('rows.pkl','rb'))
CV={'Astral','EarthEle','DivProt','Bubble','DbtS','Feint','Cloak','Evasion','Sac','BoP'}
for i in range(1,9):
    for m in('Elem','Holy','Arms','Subt'):
        r=[x for x in R if x['i']==i and x['m']==m]
        if not r: continue
        own=[x for x in r if CV&set(x['st'])]; ra=[x for x in r if {'AM','Rally'}&set(x['st'])]; ne=[x for x in r if not (CV|{'AM','Rally'})&set(x['st'])]
        print(i,m,len(r),'own',len(own),'raid',len(ra),'none',len(ne),'died',sum(x['died'] is not None for x in r),'diedNone',sum(x['died'] is not None for x in ne),'hp<90',sum(x['hp']<.9*x['mx'] for x in r), 'diedcover',[ (x['st'],round(x['hp']/x['mx'],2)) for x in r if x['died'] is not None and x not in ne])
