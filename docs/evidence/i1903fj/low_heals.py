import pickle,json,collections,numpy as np
O=pickle.load(open('ours.pkl','rb')); K=json.load(open('heal.json'))['26582959']; r=np.load('ref.npz')
import subprocess
def nm(i,c={}):
  return c.get(i) or c.setdefault(i,K['abilities'].get(str(i),str(i)))
def agg(H,secs,label,lo):
  c=collections.Counter(); n=collections.Counter()
  for t,m,sp,a,src,hp in H:
    if hp is not None and 1-hp>=lo: c[(nm(sp),src)]+=a; n[(nm(sp),src)]+=1
  print(label,f'{secs:.0f} member-s'); 
  for k,v in c.most_common(16): print(f'   {k[0][:30]:30} {k[1][:8]:8} {v/1e3/secs:5.0f}k/s  {n[k]/secs*60:5.1f}/min  {v/n[k]/1e3:5.0f}k')
SP=["Shaman-Restoration","Druid-Feral","Warrior-Arms","Rogue-Outlaw"]
ids={i:SP.index(s) for i,s in K['players'].items() if s in SP}
RH=[]
for e in K['heal']:
  if e['type']=='heal' and str(e['targetID']) in ids and 0<=e['t']<236.9:
    m=ids[str(e['targetID'])]; RH.append((e['t'],m,e['abilityGameID'],(e['amount'] or 0)+(e['overheal'] or 0),K['players'].get(str(e['sourceID']),'pet/other').split('-')[-1],r['hp'][int(e['t']*10),m]))
for lo in (.45,):
  agg(RH,(1-r['hp']>=lo).sum()/10,'REF missing>=%.2f'%lo,lo); agg([h for _,z in O for h in z['heals']],sum((1-z['hp']>=lo).sum() for _,z in O)/10,'OURS missing>=%.2f'%lo,lo)
