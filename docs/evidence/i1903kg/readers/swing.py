"""swing.py MEMBER REF PKL..: base (non-critical) white swing by 5 s bins, every enemy: reference k (n) | parties, ratio; the same on the Spirit"""
from common import *
m=sys.argv[1]
def S(Ps,sp):
    D=C.defaultdict(list)
    for P in Ps:
        for h in P['hits']:
            if h[1]==m and h[2] in(0,1) and h[3]>0 and -30<=h[0]<90 and (not sp or h[5]==SPIRIT): D[int(h[0]//10)*10].append(h[3]/(2 if h[4] else 1)/1e3)
    return D
R=[pickle.load(open(sys.argv[2],'rb'))]; O=[list(pickle.load(open(f,'rb')).values()) for f in sys.argv[3:]]
for sp in(False,True):
    r=S(R,sp); w=[S(o,sp) for o in O]; print('on the Spirit' if sp else 'every enemy')
    for b in sorted(r): print(f"  {b:4}: ref {med(r[b]):5.1f} ({len(r[b])})",*[f"| {med(x[b]):5.1f} x{med(x[b])/med(r[b]):.2f} ({len(x[b])})" for x in w if x[b]])
