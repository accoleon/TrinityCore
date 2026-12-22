"""usage: uv run --with numpy python pairs.py kills.json: the changes in pairs, three seeds of 1000 at each health curve of +21 or more"""
import json, sys; sys.path.insert(0,'.')
import numpy as np, replay as R
from run import LOW, BASE
for k in sorted((k for k in json.load(open(sys.argv[1])) if k['level']>=21),key=lambda k:-k['level']):
  f,c=R.curve(k); d=k['dur']-f; o=R.script('new',[x-f for x in c],d); b=sum(a=="bellow" and t+10<=d for t,a in o); last=((b-4,b-1),(b-3,),(b-2,))
  row=lambda **kw: round(np.mean([1000*np.isfinite(R.replay('ours',o,d,1000,seed=s,**kw,**BASE)[0].min(1)).mean() for s in (1,2,3)]))
  print(k['run'],'+%d'%k['level'],'tank + plan',row(soak='tank',raid=last),'tank + instants',row(soak='tank',need=LOW),'plan + instants',row(raid=last,need=LOW),flush=True)
