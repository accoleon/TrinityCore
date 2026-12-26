"""share.py PKL...: the median damage a second of each member over the first 40 s of the causeway fight."""
import pickle,sys,statistics as st,collections as C
from pathlib import Path; sys.path.insert(0,str(Path(__file__).resolve().parents[2]/'i1903tn-causeway'/'readers'))
from cw import pack
M=C.defaultdict(list)
for f in sys.argv[1:]:
    d=pickle.load(open(f,'rb')); p=pack(d)
    if not p: continue
    cr,s,W=p; m=C.Counter()
    for q in d['done']:
        if s<=q[0]<s+40: m[q[1]]+=q[4]
    for k,v in m.items(): M[k].append(v/40e3)
print({k:round(st.median(v)) for k,v in M.items()})
