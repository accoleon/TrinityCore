"""refusals.py SET...: casts refused across the storm's edge (158) while the Avatar lives: distinct half seconds a fight by specialization, and the half seconds in which the member began no cast within 1.5 s."""
import sys
from ev import *
A=C.Counter();B=C.Counter();TG=C.Counter();n=0
for d in sys.argv[1:]:
    for S in base.keys(d):
        lo,hi,end=fight(S);n+=1
        for g,m in S['members'].items():
            r={round(x[0]*2) for x in S['ev'] if x[1]==g and x[3]=='cast_refused' and str(x[4].get('result_id'))=='158' and lo<=x[0]<=hi};A[m[1]]+=len(r)
            ok=[x[0] for x in S['ev'] if x[1]==g and x[3] in('cast_verified','cast_unverified')]
            B[m[1]]+=sum(not any(0<=o-h/2<=1.5 for o in ok) for h in r)
            for x in S['ev']:
                if x[1]==g and x[3]=='cast_refused' and str(x[4].get('result_id'))=='158' and lo<=x[0]<=hi: TG[(m[1],str(x[4].get('target')))]+=1
print('fights',n,'half seconds with a refusal a fight',{k:round(v/n,1) for k,v in A.items()},'of them without a cast in the 1.5 s after',{k:round(v/n,1) for k,v in B.items()});print(TG.most_common(14))
