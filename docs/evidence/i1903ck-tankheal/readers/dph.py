import sys; ARG=sys.argv[1:]; sys.path.insert(0,'/tmp/ck/r')
from common import load; m=load()
from collections import defaultdict,Counter
wc=m.WclCache(m.runtime_root()/'cache'/'warcraftlogs')
H=defaultdict(lambda:[0,0]); seqs=[]
for p in m.MPLUS_STORE.glob('*/*.json'):
  import json
  d=json.loads(p.read_text())
  if not any(x.get('class')=='Paladin' and x.get('spec')=='Holy' for x in d.get('roster',[])): continue
  try:
    r=m.resolve_ref(p.stem,wc); a=[k for k,v in r.players().items() if v['spec']=='Paladin-Holy'][0]
    ev=m.ref_player_casts(r,0,r.fs(r.end_ms))[a]
  except BaseException as x: print(p.stem,'skip',str(x)[:80]); continue
  sp=[(t,s,any(x['type']==9 and x.get('cost') for x in e.get('classResources') or [])) for t,s,tg,e in ev if s in(415091,85673,85222)]
  lod=Counter(s for t,s,x in sp); print(p.stem,lod,'free',sum(not x[2] for x in sp))
  if lod[415091]<20: continue
  n15=n35=None; seq=[]
  for i,(t,s,paid) in enumerate(sp[:-1]):
    if sp[i+1][0]-t>11.5:  # a proc could have run out unseen
        n15=None; continue
    hit=not sp[i+1][2]
    if not paid: k=0
    if n15 is None: 
        if hit: n15=0
        continue
    H[(s,min(n15,6))][0]+=1; H[(s,min(n15,6))][1]+=hit
    n15=0 if hit else n15+1
for k in sorted(H): print(k,H[k],round(H[k][1]/H[k][0],2))
