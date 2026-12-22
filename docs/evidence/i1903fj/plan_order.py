"""usage: uv run --with numpy python plan_order.py kills.json: which raid cooldown (Healing Tide Totem | Spirit Link Totem | Rallying Cry) serves which bellow, all three changes in"""
import json, sys; sys.path.insert(0,'.')
import numpy as np, replay as R
from run import LOW, BASE
kills=json.load(open(sys.argv[1]))
P={"3,6|4|5":((2,5),(3,),(4,)),"3,6|5|4":((2,5),(4,),(3,)),"2,5|4|6":((1,4),(3,),(5,)),"2,5|6|4":((1,4),(5,),(3,)),"3,6|2|5":((2,5),(1,),(4,)),"5|4|6":((4,),(3,),(5,)),"2,5|3|6":((1,4),(2,),(5,)),"3,6|6|5":((2,5),(5,),(4,)),"3,6|4|6":((2,5),(3,),(5,))}
for run in (26582959,27596246):
  k=next(x for x in kills if x['run']==run); f,c=R.curve(k); d=k['dur']-f; o=R.script('new',[x-f for x in c],d); sh=0 if run==26582959 else 1
  for n,w in P.items():
    w=tuple(tuple(i+sh for i in x) for x in w)
    l=[1000*np.isfinite(R.replay('ours',o,d,1000,soak='tank',raid=w,need=LOW,seed=s,**BASE)[0].min(1)).mean() for s in range(1,6)]; print(run,'(+1)' if sh else '',n,[round(x) for x in l],round(np.mean(l)),flush=True)
