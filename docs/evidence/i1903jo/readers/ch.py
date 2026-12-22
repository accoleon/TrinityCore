import sys; sys.path.insert(0,'rd')
from common import *
P=pickle.load(open(sys.argv[1],'rb'))[sys.argv[2]]; lo,hi=float(sys.argv[3]),float(sys.argv[4]); ks=sys.argv[5].split(',')
for t,m,k,d in P['other']:
    if lo<=t<hi and k in ks: print(round(t,1),m,k,{a:(round(b,1) if isinstance(b,float) else b) for a,b in d.items() if a not in('group','instance_id','chain','map') and b not in ('',0,None,False)})
