import json,collections,numpy as np
K=next(k for k in json.load(open('kills.json')) if k['run']==26582959); H=json.load(open('heal.json'))['26582959']
pl=H['players']; ab=H['abilities']; name=lambda a: ab.get(str(a),str(a))
SP=["Shaman-Restoration","Druid-Feral","Warrior-Arms","Rogue-Outlaw"]; ids={i:SP.index(s) for i,s in pl.items() if s in SP}
OUT=("Frenzied Regeneration","Crimson Vial","Healing Tide","Concentrated Silvermoon Health Potion")
N=2370; hp=np.full((N,4),np.nan); raw=np.zeros((N,4)); eff=np.zeros((N,4)); dm=np.zeros((N,4)); mx=np.zeros((N,4)); own=np.zeros((N,4))
ev=sorted([(e['t'],0,e) for e in K['taken'] if str(e['targetID']) in ids]+[(e['t'],1,e) for e in H['heal'] if str(e['targetID']) in ids and e['type']=='heal'],key=lambda x:x[:2])
last=[1]*4; lm=[HPX for HPX in (1041660,946740,999520,954920)]; at=0
for t,h,e in ev:
  if t>=237: break
  m=ids[str(e['targetID'])]; s=int(t*10)
  while at<=s and at<N: hp[at]=last; mx[at]=lm; at+=1
  if t<0: 
    if e.get('maxHitPoints'): last[m]=e['hitPoints']/e['maxHitPoints']
    continue
  v=(e['amount'] or 0)+(e.get('overheal') or 0)
  if h:
    if name(e['abilityGameID']) not in OUT: raw[s,m]+=v
    else: own[s,m]+=v
    eff[s,m]+=e['amount'] or 0
  else: dm[s,m]+=e.get('amount') or 0
  if e.get('maxHitPoints'): last[m]=e['hitPoints']/e['maxHitPoints']; lm[m]=e['maxHitPoints']; 
while at<N: hp[at]=last; mx[at]=lm; at+=1
np.savez('ref.npz',hp=hp,raw=raw,eff=eff,dm=dm,mx=mx,own=own)
miss=1-hp   # health at the start of each 0.1 s
B=[7.3+2.5+0]; bel=[t for t in (9.5,52,96.5,137.7,176.8,216.8)]
bel=[K0 for K0 in sorted({round(e['t'],1) for e in K['taken'] if 'ellow' in name(e['abilityGameID']) and (e.get('unmitigatedAmount') or 0)>8e5})]; print('bellows',bel)
T=np.arange(N)/10; pre=np.zeros(N,bool); post=np.zeros(N,bool)
for b in bel: pre|=(T>b-4)&(T<b); post|=(T>=b)&(T<b+11)
ed=(.05,.15,.30,.45,.60)
def show(l,mask,x=raw):
  print(l)
  for m in list(range(4))+[None]:
    r=[]
    for k in range(6):
      q=(np.digitize(miss,ed)==k)&mask[:,None]
      if m is not None: z=np.zeros_like(q); z[:,m]=q[:,m]; q=z
      r.append(f"{x[q].sum()/max(q.sum(),1)/100:5.0f}({q.sum()/10:4.0f}s)")
    print('  ',SP[m][:12] if m is not None else 'all',' '.join(r))
show('all',np.ones(N,bool)); show('pre bellow',pre); show('bellow',post); show('other',~pre&~post)
# total by time after a big hit (>=30% of max)
for lag in (0,.5,1,1.5,2,3,4,6):
  v=[]
  for m in range(4):
    for s in np.where(dm[:,m]>.3*mx[:,m])[0]:
      a=int(s+1+lag*10); v.append(raw[a:a+5,m].sum()/500)
  print('after a hit of 30%',lag,round(np.mean(v)),len(v))
