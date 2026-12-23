import pickle
for x in pickle.load(open('qf.pkl','rb')):
    if x['enc']==3208 and x['inst']==2:
        g=next(k for k,v in x['pl'].items() if v[0]==71)
        for t,q,ty,d in x['taken']:
            if q==g and t-x['a']<9000: print(round((t-x['a'])/1000,1),d['spell'],round(d['original']/1e3),'k',{k:d[k] for k in d if 'hp' in k or 'over' in k})
