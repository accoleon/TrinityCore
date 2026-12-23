"""long.py: the long +24 stretches: every sixteen seconds the creatures alive, members dead, damage dealt in M a second"""
from gap import S,tot,deadset
import collections as C, lib
for k,a,b in(('rgba',1368,1642),('rgbc',1706,1862),('rgbd',1568,1823),('qzbc',1514,1755),('qzbb',1514,1678)):
    s=S[k]; T=tot(s); D=deadset(s); print(k)
    for i in range(a-20,b+5,16):
        g=[x for x in s.alive.get(i,()) if T[x]>1e6]
        dm=sum(s.dmg[q].get(j,0) for q in lib.SPECS for j in range(i,i+16))/16e6
        print('  ',i,'%.2f M/s'%dm,sorted(D[i]) if i<len(D) else '',dict(C.Counter(str(getattr(s,'entry',{}).get(x,x)) for x in g)))
