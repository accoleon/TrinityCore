import pickle,bisect,numpy as np
E=pickle.load(open('log.pkl','rb')); T0=1795316223444-1795313041570+6700
ab=[e for e in E[('Healing','Friendlies')] if e.get('abilityGameID')==115069 and e.get('targetID')==4]
tk=[e for e in E[('DamageTaken','Friendlies')] if e.get('abilityGameID')==124255 and e.get('targetID')==4]
allt=[e for e in E[('DamageTaken','Friendlies')] if e.get('targetID')==4 and e.get('maxHitPoints')]
at=[e['timestamp'] for e in allt]
def res(t):
    i=min(bisect.bisect_left(at,t),len(allt)-1); return allt[i]
bt=[e['timestamp'] for e in E[('Buffs','Friendlies')] if e.get('abilityGameID')==1260619 and e['type'] in('applybuff','refreshbuff')]
rm=[e['timestamp'] for e in E[('Buffs','Friendlies')] if e.get('abilityGameID')==1260619 and e['type']=='removebuff']
pbt=sorted({e['timestamp'] for e in E[('Casts','Friendlies')] if e.get('abilityGameID')==119582 and e['type']=='cast'})
ev=sorted([(e['timestamp'],0,e) for e in tk]+[(e['timestamp'],1,e) for e in ab]+[(t,2,None) for t in pbt],key=lambda x:x[:2])
pool=0;rows=[];hist=[]
btset=set(bt)|{t-1 for t in bt}
for t,k,e in ev:
    if k==0: pool=e['unmitigatedAmount']*19; hist.append((t,pool))
    elif k==2: pool*=.4
    else:
        before=pool; pool+=e['amount']; r=res(t)
        w=[p for x,p in hist if t-x<=5000]
        rows.append((t,e['amount'],before,pool,r['hitPoints'],r['maxHitPoints'],np.mean(w) if w else 0,e.get('extraAbilityGameID'),t in btset))
A=rows
if __name__=='__main__':
    y=np.array([r[-1] for r in A]); print(len(A),y.sum())
    F={'hit/maxhp':[r[1]/r[5] for r in A],'pool/maxhp':[r[3]/r[5] for r in A],'pool/hp':[r[3]/max(r[4],1) for r in A],'hit/hp':[r[1]/max(r[4],1) for r in A],'pool/avg5':[r[3]/max(r[6],1) for r in A],'hit/pool':[r[1]/r[3] for r in A],'tick/hp':[r[3]/20/max(r[4],1) for r in A]}
    for k,v in F.items():
        v=np.array(v); o=np.argsort(v); r=np.empty(len(v)); r[o]=np.arange(len(v)); auc=(r[y].mean()-(y.sum()-1)/2)/( (~y).sum())
        # best thresh
        best=max(((v>=q)==y).mean() for q in np.quantile(v,np.linspace(0,1,200)))
        print(k,'AUC %.3f acc %.3f'%(auc,best), 'yes q',np.round(np.quantile(v[y],[0,.05,.25,.5]),2),'no q',np.round(np.quantile(v[~y],[.5,.75,.95,1]),2))
    for r in A[:60]: print(round((r[0]-T0)/1000,2),r[1]//1000,r[2]//1000,r[3]//1000,'hp',r[4]//1000,r[5]//1000,int(r[-1]),r[7])
    for ratio in(1.0,1.1,1.2,1.3,1.4,1.5,1.75,2.0):
        hit={r[0] for r in A if r[6]>0 and r[3]>=ratio*r[6]}
        ev2=sorted([(t,0) for t in hit]+[(t,1) for t in pbt])
        for consume in(True,False):
            until=0;up_=0;ap=0
            for t,k in ev2:
                if k==0:
                    ap+=until<t; until=t+5000
                else:
                    up_+=until>=t
                    if consume: until=0
            print(ratio,'consume',consume,'PB with it %d/%d applications %d (log 130/185, applications 145)'%(up_,len(pbt),ap),end=' ; ')
        y2=np.array([r[-1] for r in A]);h2=np.array([r[0] in hit for r in A]);print('hits',h2.sum(),'agree %.2f'%(h2==y2).mean())
