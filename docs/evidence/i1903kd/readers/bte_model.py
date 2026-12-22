"""bte_model.py: our Outlaw's Between the Eyes bonus stacks over the Nanea fights, replayed from its casts (combo points unknown in the log: 6.7 spent, 16 s) under the script as it stands and as corrected"""
import pickle,random
random.seed(1)
for w in('w2','w3','w4'):
    O=pickle.load(open(f'js/{w}.pkl','rb'))
    for p,v in O.items():
        c=[r[0] for r in v['rows'] if r[1]=='Saed' and r[3]=='cast_verified' and r[4]['spell']==315341 and 0<=r[0]]
        if not c: continue
        T=max(r[0] for r in v['rows'] if r[1]=='Saed' and r[3]=='cast_verified')
        res=[]
        for fixed in(0,1):
            tot=0
            for _ in range(200):
                for t in c:
                    d=random.random()<.45; dur=min(16,T-t)
                    tot+= (2*dur if d else dur) if fixed else (2*min(2,dur) if d else dur)
            res.append(round(tot/200/T,2))
        print(w,p,'casts/min',round(len(c)*60/T,1),'mean stacks now',res[0],'corrected',res[1])
