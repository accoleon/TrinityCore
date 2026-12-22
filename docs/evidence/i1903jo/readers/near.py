import sys; sys.path.insert(0,'rd')
from common import *
P=pickle.load(open(sys.argv[1],'rb'))[sys.argv[2]]; lo,hi=float(sys.argv[3]),float(sys.argv[4])
for t,m,k,d in P['other']:
    if lo<=t<hi and m==sys.argv[5] and (len(sys.argv)<7 or any(w in k for w in sys.argv[6].split(','))): print(round(t,2),k,json.dumps({a:(round(b,1) if isinstance(b,float) else b) for a,b in d.items() if a not in('group','instance_id','chain','map') and b not in ('',0,None,False)})[:330])
