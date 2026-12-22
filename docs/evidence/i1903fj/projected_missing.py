import json,numpy as np,pickle
z=np.load('ref.npz'); hp,raw,dm,mx,own=[z[k] for k in ('hp','raw','dm','mx','own')]; N=len(hp)
K=next(k for k in json.load(open('kills.json')) if k['run']==26582959); SP=["Shaman-Restoration","Druid-Feral","Warrior-Arms","Rogue-Outlaw"]
ids={i:SP.index(s) for i,s in K['players'].items() if s in SP}; KN={1234681,1235125,1234846}
kn=np.zeros((N,4))
print({a:K['abilities'].get(str(a)) for a in {e['abilityGameID'] for e in K['taken'] if str(e['targetID']) in ids}})
for e in K['taken']:
  if str(e['targetID']) in ids and 0<=e['t']<237 and 'ellow' in K['abilities'].get(str(e['abilityGameID']),'') or e['abilityGameID']==1234846 and str(e['targetID']) in ids and 0<=e['t']<237: kn[int(e['t']*10),ids[str(e['targetID'])]]+=e['amount'] or 0
ED=np.array((.05,.15,.30,.45,.60,.80))
def fwd(k,h): c=np.vstack([np.zeros((1,4)),np.cumsum(k,0),]); idx=np.minimum(np.arange(len(k))+h,len(k)); return c[idx]-c[:len(k)]
def tab(ps,h,ed=ED):
  S=np.zeros(len(ed)+1);C=S.copy()
  for hp,raw,kn,mx in ps:
    x=1-hp+fwd(kn,h)/mx; b=np.digitize(x,ed)
    for k in range(len(ed)+1): S[k]+=raw[b==k].sum(); C[k]+=(b==k).sum()
  return S/np.maximum(C,1)*10/1e3,C/10
np.random.seed(1); g=np.random.default_rng(7)
def check(t,h,ed=ED,n=1000,cvs=None,seed=1):
  rng=np.random.default_rng(seed); f=fwd(kn,h); x=np.tile(hp[0]*mx[0],(n,1)); dead=np.zeros((n,4),bool); when=[]; ins=[]; med=np.zeros((N,4))
  for s in range(N):
    if s and (mx[s]!=mx[s-1]).any(): x*=mx[s]/mx[s-1]
    x-=dm[s]; nd=(x<=0)&~dead; when+=[s/10]*int(nd.any(1).sum()); dead|=nd
    if s%20==0: Z=[rng.gamma(1/c**2,c**2,(n,4)) for c in sorted(set(cvs))]; 
    k=np.digitize(1-x/mx[s]+f[s]/mx[s],ed); cv=np.array(cvs)[k]; z_=sum(np.where(cv==c,Zc,0) for c,Zc in zip(sorted(set(cvs)),Z))
    x=np.where(dead,0,np.minimum(x+t[k]*100*z_+own[s],mx[s])); q=np.percentile(x/mx[s],[10,50,90],axis=0); ins.append((hp[s]>=q[0]-.02)&(hp[s]<=q[2]+.02)); med[s]=q[1]
  ins=np.array(ins); hurt=hp<.9
  return int(dead.any(1).sum()), {m:int(dead[:,i].sum()) for i,m in enumerate(SP)}, 'band',round(ins[hurt].mean()*100),'rmse',round(np.sqrt(((med-hp)**2).mean()),3), np.histogram(when,[0,40,80,120,160,200,216,240])[0]
def cvof(h,ed=ED):
  x=1-hp+fwd(kn,h)/mx; out=[]
  for k in range(len(ed)+1):
    v=[raw[s:s+20,m].sum() for m in range(4) for s in range(0,N-20,5) if np.digitize(x[s,m],ed)==k]; out.append(round(float(np.std(v)/np.mean(v)),2) if len(v)>5 else .6)
  return out
if __name__=='__main__':
  for h in (0,10,20,30,40):
    t,c=tab([(hp,raw,kn,mx)],h); cv=cvof(h); print('ahead',h/10,t.round(),c.round(),cv); print('    ',check(t,h,cvs=cv))
