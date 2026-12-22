"""loop.py: spells in which a dealer takes and drops the same ordered target every update: seconds, idle seconds, damage lost"""
import sys;sys.argv=['x']
from cause import *
import re
r,o=pickle.load(open('gaps.pkl','rb')); A=C.Counter(); I=C.Counter(); M=C.Counter(); W=[]
for x in o:
    if x['spec']=='Subtlety' or x['alive']<5: continue
    dps=x['dmg']/x['alive']/1e6; run=None; k0=None
    E=[(t,json.loads(p)) for t,k,p,_,_ in x['ev'] if k=='target.assist' and '"drop"' in p]
    def fl():
        if run and run[2]>=5:
            g=sum(max(0,min(q,run[1])-max(p,run[0])) for p,q in x['gaps']); A[k0]+=run[1]-run[0]; I[k0]+=g; M[k0]+=g*dps; W.append((round(g,1),x['spec'],x['run'],x['party'],x['sec'],round(run[0]),round(run[1]-run[0],1),run[2],k0))
    for t,d in E:
        k=(d['target'],re.sub(r"'.*?'|\d+",'#',d['reason'])[:60])
        if run and k==k0 and t-run[1]<0.5: run[1]=t; run[2]+=1
        else:
            fl(); run=[t,t,1]; k0=k
    fl()
for k,v in M.most_common(14): print(k,f"{A[k]:.0f} s, idle {I[k]:.0f} s, {v:.0f} M")
W.sort(reverse=True); print(*W[:14],sep='\n')
