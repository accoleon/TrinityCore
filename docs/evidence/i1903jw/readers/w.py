"""w.py PKL PARTY A B: what each member strikes from A to B, damage by enemy entry per 5 s"""
import sys; sys.path.insert(0,'rd')
from common import *
P=pickle.load(open(sys.argv[1],'rb'))[sys.argv[2]]; a,b=float(sys.argv[3]),float(sys.argv[4])
q=C.defaultdict(C.Counter)
for x in P['done']:
    if a<=x[0]<b: q[(int(x[0]//5*5),x[1])][(x[4],x[5].split('-')[-1][-3:] if isinstance(x[5],str) else x[5])]+=x[3]
for k,c in sorted(q.items()): print(k,[(e,round(v/5e3)) for e,v in c.most_common(4)])
