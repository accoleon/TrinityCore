import pickle,collections,statistics as st,sys,math
from pathlib import Path; sys.path[:0]=[str(Path(__file__).resolve().parent.parent/'i1903eu'),str(Path(__file__).resolve().parent)]
import ours_need as O
F=[f for k in O.SETS for f in pickle.load(open(f"/tmp/fi/g_{k}.pkl","rb"))]
q=lambda v:[round(x,2) for x in st.quantiles(v,n=10)] if len(v)>9 else [round(x,2) for x in v]
R=collections.defaultdict(list);D=collections.defaultdict(list);K=collections.defaultdict(collections.Counter)
for f in F:
    o,d=f['o'],f['d'];b=min(o['chosen']//3*3,12)
    if o.get('draw_s',-1)>=0: D[b].append(o['draw_s'])
    if o['outcome']=='kill': R[b].append(o['fight_s']/max(d['proj_kill_s'],1) if d['proj_kill_s']>0 else 0)
    K[b][o['outcome']]+=1; K[b]['deaths']+=len(f['deaths'])
for b in sorted(D): print(b,'draw deciles',q(D[b])); print('   fought/projected deciles',q(R[b]),dict(K[b]))
