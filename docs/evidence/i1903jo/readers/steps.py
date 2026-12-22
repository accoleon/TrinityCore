"""steps.py PKL..: the tank's stand steps 0..+31 s that end farther from the Spirit than its melee reach while they began inside it: kind, seconds"""
import sys; sys.path.insert(0,'rd')
from common import *
K=C.Counter(); ex=None
for f in sys.argv[1:]:
    for n,P in pickle.load(open(f,'rb')).items():
        for t,m,k,d in P['other']:
            if m=='tank' and k=='pull.stand' and 0<=t<31:
                K[d.get('result'),d.get('kind'),d.get('why'),d.get('anchor_why')]+=1
                if n=='hd': print(round(t,1),{a:b for a,b in d.items() if a not in('group','instance_id','chain')})
print(K.most_common(20))
