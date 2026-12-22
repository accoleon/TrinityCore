import sys,json,collections,numpy as np; sys.path.insert(0,'/home/accoleon/wowmidnight/stacks/active/i1903fj/tree/docs/evidence/i1903ev')
import hoardlib as h
OUT={22842,185311,114942,108280}; ED=np.array((.05,.15,.30,.45,.60)); SP=['Resto','Feral','Arms','Outlaw']
def pulls(spec,cut=True):
  con,runs=h.connect(spec)
  for p in h.pulls(con,runs):
    who={g:SP.index(s) for g,s in p['members'].items() if s in SP}
    if len(who)<4: continue
    guid={f"Player-1-{g:08X}":m for g,m in who.items()}
    al=min([a for a,_,_ in p['deaths']] or [(p['end']-p['start'])/1000]) if cut else (p['end']-p['start'])/1000
    N=int(al*10); 
    if N<100: continue
    hp=np.ones((N,4)); raw=np.zeros((N,4)); dm=np.zeros((N,4)); mx=np.zeros((N,4)); last=[1.]*4; lm=[1.1e6]*4; at=0; heals=[]
    rows=[]
    for t,g,pl in con.execute("select t,guid,payload from event where t between ? and ? and subsystem='Combat' and feature='heal' and type='done'",(p['start'],p['start']+N*100)):
      d=json.loads(pl); m=guid.get(d['target_guid'])
      if m is not None: rows.append((t,1,m,d,g))
    for g,m in who.items():
      for t,x,y,k,d in h.rows(con,g,p['start'],p['start']+N*100,['Combat.damage.taken']): rows.append((t,0,m,d,g))
    rows.sort(key=lambda r:r[:2]); bel=[]
    for t,hh,m,d,g in rows:
      s=int((t-p['start'])/100)
      while at<=min(s,N-1): hp[at]=last; mx[at]=lm; at+=1
      if s>=N: break
      if hh:
        if d.get('spell') not in OUT: raw[s,m]+=d['amount']
        heals.append((s/10,m,d.get('spell'),d['amount'],p['members'].get(g,'?'),last[m]))
        last[m]=d['target_hp']/max(1,d['target_max_hp']); lm[m]=d['target_max_hp']
      elif d.get('max_hp'):
        dm[s,m]+=d.get('damage') or 0; last[m]=d['hp']/d['max_hp']; lm[m]=d['max_hp']
        if d.get('spell') in (1234681,1235125) and (d.get('original') or 0)>6e5 and (not bel or s/10-bel[-1]>5): bel.append(s/10)
    while at<N: hp[at]=last; mx[at]=lm; at+=1
    yield p,dict(hp=hp,raw=raw,dm=dm,mx=mx,bel=bel,N=N,heals=heals)
def table(P,extra=0):
  S=np.zeros((2,6)); C=np.zeros((2,6))
  for p,z in P:
    T=np.arange(z['N'])/10; ph=np.zeros(z['N'],int)
    for b in z['bel']: ph[(T>=b-4)&(T<b)]=1
    b_=np.digitize(1-z['hp'],ED)
    for q in (0,1):
      for k in range(6):
        w=(b_==k)&(ph[:,None]==q); S[q,k]+=z['raw'][w].sum(); C[q,k]+=w.sum()
  return S/np.maximum(C,1)*10/1e3,C/10
if __name__=='__main__':
  P=list(pulls(sys.argv[1])); t,c=table(P); print(len(P),'pulls'); print(t.round()); print(c.round())
  import pickle; pickle.dump([(dict(id=p['id'],party=p['party']),z) for p,z in P],open(sys.argv[2],'wb'))
