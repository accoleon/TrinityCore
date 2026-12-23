# whole amounts (of 100) against the crystal states of every continuous Normal hunt. "too high" cannot come from an
# event the reading missed, "too low" can, so it weighs less.
import sys,os,itertools,numpy as np; sys.path.insert(0,'/tmp/i1378j-w/tools')
from lp import rows,CUT,K
al=[a for a in open('/tmp/i1378j-w/normal.txt').read().split() if a not in CUT and os.path.exists(f'/tmp/i1378j-w/lab/{a}.json')]
r=[x for a in al for x in rows([a])]
C=np.array([c for c,h,_,_ in r]); H=np.array([h for c,h,_,_ in r]); up=H>0
G=np.array(list(itertools.product(range(4,8),range(2,8),range(6,24),range(1,9),range(6,26),range(1,16))),float)
V=[np.maximum(G[i:i+20000]@C.T-H,0) for i in range(0,len(G),20000)]
print('hunts',len({x[2] for x in r}),'states',len(r)//1)
allv=[]
for w in (1,2,5):
    S=np.concatenate([(v*np.where(up,w,1)).sum(1) for v in V]); o=np.argsort(S)[:3]; m=S<=S.min()*1.1
    print('weight',w,'best',[dict(zip(K,G[i].astype(int).tolist())) for i in o],round(S.min()),'within 10%:',{k:(int(G[m][:,j].min()),int(G[m][:,j].max())) for j,k in enumerate(K)})
    allv.append(G[m])
A=np.concatenate(allv); print('union',{k:(int(A[:,j].min()),int(A[:,j].max())) for j,k in enumerate(K)})
for cand in sys.argv[1:]:
    x=np.array([float(q) for q in cand.split(',')]); v=np.maximum(C@x-H,0); print(cand,'high',round(v[up].sum()),'low',round(v[~up].sum()),'states right',f'{(v<.01).mean():.0%}')
