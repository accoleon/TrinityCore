import numpy as np
z=np.load('ref.npz'); hp,raw,eff,dm,mx,own=[z[k] for k in ('hp','raw','eff','dm','mx','own')]; N=len(hp); T=np.arange(N)/10
bel=[9.5,51.7,96.5,136.7,176.8,216.8]; M=["Resto","Feral","Arms","Outlaw"]
ED=np.array((.05,.15,.30,.45,.60)); phase=np.zeros(N,int)
for b in bel: phase[(T>=b-4)&(T<b)]=1
b_=np.digitize(1-hp,ED)
tab=np.zeros((2,6))
for p in (0,1):
  for k in range(6):
    q=(b_==k)&(phase[:,None]==p); tab[p,k]=raw[q].sum()/max(q.sum(),1)*10/1e3
tab[1,3:]=np.maximum(tab[1,3:],tab[0,3:]); print(tab.round())
old=np.array([60,60,109,142,185,274.]); 
# residual cv over windows
exp=np.zeros((N,4))
for p in (0,1): exp[phase==p]=tab[p][b_[phase==p]]*100
for w in (5,10,20,40,80):
  a=raw[:N//w*w].reshape(-1,w,4).sum(1); e=exp[:N//w*w].reshape(-1,w,4).sum(1)
  busy=(1-hp[:N//w*w].reshape(-1,w,4).mean(1))>.10
  cv=lambda s: np.sqrt((((a-e)[s])**2).sum()/((e[s])**2).sum())
  pt=(a.sum(1)-e.sum(1)); print('window',w/10,'cv one member',round(cv(np.ones_like(busy)),2),'hurt',round(cv(busy),2),'party total',round(np.sqrt((pt**2).sum()/(e.sum(1)**2).sum()),2), 'corr between members',round(np.mean([np.corrcoef((a-e)[:,i],(a-e)[:,j])[0,1] for i in range(4) for j in range(i)]),2))
# lag autocorrelation of 1 s residuals
a=raw.reshape(-1,10,4).sum(1); e=exp.reshape(-1,10,4).sum(1); r=(a-e)
print('autocorr 1s',[round(np.mean([np.corrcoef(r[:-l,m],r[l:,m])[0,1] for m in range(4)]),2) for l in (1,2,3,4,6)])
def sim(tab,noise=0,n=1,seed=1,pot=True,cvw=20,phaseon=True):
  rng=np.random.default_rng(seed); x=np.tile(hp[0]*mx[0],(n,1)); low=np.ones((n,4)); dead=np.zeros((n,4),bool); tr=np.zeros((N,4)); 
  dt=np.full((n,4),np.inf)
  for s in range(N):
    if s and (mx[s]!=mx[s-1]).any(): x*=mx[s]/mx[s-1]
    x-=dm[s]; 
    nd=~dead&(x<=0); dt[nd]=s/10; dead|=nd
    k=np.digitize(1-x/mx[s],ED); g=tab[phase[s] if phaseon else 0][k]*1e3*.1
    if noise:
      if s%cvw==0: z_=rng.gamma(1/noise**2,noise**2,(n,4))
      g=g*z_
    x+=g+own[s]; x=np.where(dead,0,np.minimum(x,mx[s])); tr[s]=np.median(x/mx[s],axis=0)
  return tr,dt
for nm,t,ph in (('old table',np.array([old,old]),False),('new',tab,True),('new, no pre phase',tab,False)):
  tr,dt=sim(t,phaseon=ph); print(nm,'rmse',np.sqrt(((tr-hp)**2).mean(0)).round(3),'bias',(tr-hp).mean(0).round(3),'dead',dt)
  for cv in (.2,.45,.7,.9): 
    d=sim(t,cv,1000,phaseon=ph)[1]; print('   cv',cv,'lost',np.isfinite(d.min(1)).sum(),{M[i]:int(np.isfinite(d[:,i]).sum()) for i in range(4)}, 'when',np.histogram(d[np.isfinite(d)],[0,40,80,120,160,200,240])[0])
  for b in bel: 
    s=int(b*10); print('   ',b,'before log',hp[s-3].round(2),'model',tr[s-3].round(2),'after log',hp[s+3].round(2),'model',tr[s+3].round(2))
print('--- calibration of the swings: share of member-seconds whose logged health lies in the replays 10-90% band (80 is right), and lost')
def cal(tab,cv,w=20,n=400,seed=3,shared=0.0):
  rng=np.random.default_rng(seed); x=np.tile(hp[0]*mx[0],(n,1)); dead=np.zeros((n,4),bool); ins=np.zeros((N,4)); wid=np.zeros((N,4))
  for s in range(N):
    if s and (mx[s]!=mx[s-1]).any(): x*=mx[s]/mx[s-1]
    x-=dm[s]; dead|=x<=0
    if s%w==0: z_=rng.gamma(1/cv**2,cv**2,(n,4))
    g=tab[phase[s]][np.digitize(1-x/mx[s],ED)]*1e2*z_
    x=np.where(dead,0,np.minimum(x+g+own[s],mx[s])); q=np.percentile(x/mx[s],[10,90],axis=0); ins[s]=(hp[s]>=q[0]-.02)&(hp[s]<=q[1]+.02); wid[s]=q[1]-q[0]
  hurt=hp<.9
  return round(ins[hurt].mean()*100),round(wid[hurt].mean(),2),int(dead.any(1).sum()*1000/n)
for w in (10,20,40):
  for cv in (.2,.3,.45,.6,.8): print(w/10,cv,cal(tab,cv,w))
