"""strike.py PKL..: a dealer's damage on its ordered focus target over its whole damage, times the creatures struck by the party in those seconds (FocusEnemies), by member and target; orders on Effigies: seconds, members at once"""
import sys; sys.path.insert(0,'rd')
from common import *
A=C.defaultdict(lambda:[0,0,0]); T=C.Counter()
def gid(k): return int(k.split('-')[-1],16) if isinstance(k,str) else k
for f in sys.argv[1:]:
    for n,P in pickle.load(open(f,'rb')).items():
        cre=C.defaultdict(set)
        for x in P['done']: 
            for s in (int(x[0])-1,int(x[0]),int(x[0])+1): cre[s].add(x[5])
        for m in ('Feral','Arms','Outlaw'):
            iv=[];cur=None
            for t,mm,k,d in P['other']:
                if mm!=m or k!='controller.order' or d.get('kind')!='target': continue
                if d['state']=='accepted':
                    if cur: iv.append((*cur,t))
                    cur=(t,d.get('target_guid'),d.get('target_entry'))
                elif cur and d['state'] in('landed','missed','cancelled','refused'): iv.append((*cur,t)); cur=None
            for a,g,e,b in iv:
                if a<-2 or a>70: continue
                if e==EFFIGY: T[m]+=b-a
                for x in P['done']:
                    if x[1]==m and a+1<=x[0]<b:
                        q=A[m,e]; hit=gid(x[5])==gid(g) if g else x[4]==e
                        if hit: q[0]+=x[3]*len(cre[int(x[0])])
                        q[1]+=x[3]
for (m,e),q in sorted(A.items(),key=lambda z:str(z)):
    if q[1]>2e7: print(m,e,f'{q[0]/q[1]:.2f} enemies worth, {q[1]/1e6:.0f}M')
print({m:round(v/ (len(sys.argv)-1)/11,1) for m,v in T.items()},'s of orders on Effigies a party')
