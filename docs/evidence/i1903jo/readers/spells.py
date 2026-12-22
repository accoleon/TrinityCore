import sys,pickle,collections as C
sys.path.insert(0,'rd')
from names import N
c=C.Counter()
for f in sys.argv[1:]:
    for P in pickle.load(open(f,'rb')).values():
        for x in P['casts']: c[x[1],x[2],bool(x[3])]+=1
for m in ('tank','Feral','Arms','Outlaw'): print(m,[(k[1],N(k[1]),'T' if k[2] else '-',n) for k,n in c.most_common() if k[0]==m and n>4])
