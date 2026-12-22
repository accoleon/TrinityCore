"""size60.py REF PKL..: base (non-critical) hit on every enemy, -10..60 s, by member and ability: reference k (hits), ours k and ratio; medians, so that one buffed cast does not carry it"""
from common import *
from names import N
R=pickle.load(open(sys.argv[1],'rb')); AB=R['abil']
def tab(Ps):
    D=C.defaultdict(list)
    for P in Ps:
        for x in P['hits']:
            if -10<=x[0]<60 and x[1]!='healer' and x[3]>0: D[x[1],x[2]].append(x[3]/(2 if x[4] else 1)/1e3)
    return D
r=tab([R]); W=[tab(list(pickle.load(open(f,'rb')).values())) for f in sys.argv[2:]]
for q in sorted(r,key=lambda q:(q[0],-sum(r[q]))):
    if len(r[q])<6 or sum(r[q])<400: continue
    a=med(r[q]); print(f"{q[0]:7}{q[1]:8} {(AB.get(q[1]) or '')[:24]:24} ref {a:7.1f}k ({len(r[q])})",*[f"| {med(w[q]):7.1f}k x{med(w[q])/a:.2f} mean x{(sum(w[q])/len(w[q]))/(sum(r[q])/len(r[q])):.2f} ({len(w[q])})" if w.get(q) else '| -' for w in W])
