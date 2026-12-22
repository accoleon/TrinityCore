"""effdet.py PKL PARTY FROM TO: damage a second on the Effigies by member and the target orders on them"""
import sys; sys.path.insert(0,'rd')
from common import *
P=pickle.load(open(sys.argv[1],'rb'))[sys.argv[2]]; lo,hi=int(sys.argv[3]),int(sys.argv[4])
for m in ORDER:
    print(f'{m:7}',' '.join(f"{sum(x[3] for x in P['done'] if x[1]==m and x[4]==EFFIGY and s<=x[0]<s+1)/1e3:4.0f}" for s in range(lo,hi)), '| all M', ' '.join(f"{sum(x[3] for x in P['done'] if x[1]==m and s<=x[0]<s+1)/1e6:3.1f}" for s in range(lo,hi)))
for t,m,k,d in P['other']:
    if lo<=t<hi and k=='controller.order' and d.get('kind')=='target' and d['state'] in('accepted','landed','missed','refused','cancelled'): print(round(t,1),m,d['state'],d.get('role'),d.get('target_entry'),d.get('reason',''))
