"""state.py REF PKL..: the Arms warrior's base swing on the first Spirit in 0..40 s by the buffs up (A Avatar 107574, V Violent Euphoria 1270731, C within 10 s of his Colossus Smash): median k (n)"""
from common import *
def st_(P,ref):
    A=C.defaultdict(list)
    if ref:
        for x in sorted(P['buffs'],key=lambda x:x[0]):
            if x[3]=='Arms' and x[4] in(107574,1270731) and x[1] in('applybuff','removebuff'): A[x[4]].append((x[0],x[1]=='applybuff'))
    else:
        for t,m,s,w,*_ in sorted(P['auras'],key=lambda x:x[0]):
            if m=='Arms' and s in(107574,1270731): A[s].append((t,w!='remove'))
    cs=[c[0] for c in P['casts'] if c[1]=='Arms' and c[2]==167105]
    D=C.defaultdict(list)
    for h in P['hits']:
        if h[1]=='Arms' and h[2] in(0,1) and h[5]==SPIRIT and 0<=h[0]<40:
            up=lambda s:([v for t,v in A[s] if t<=h[0]] or [False])[-1]
            D[('A' if up(107574) else '-')+('V' if up(1270731) else '-')+('C' if any(0<h[0]-c<10 for c in cs) else '-')].append(h[3]/(2 if h[4] else 1)/1e3)
    return D
r=st_(pickle.load(open(sys.argv[1],'rb')),True); W=[]
for f in sys.argv[2:]:
    D=C.defaultdict(list)
    for P in pickle.load(open(f,'rb')).values():
        for k,v in st_(P,False).items(): D[k]+=v
    W.append(D)
for k in sorted(set(r)|{k for w in W for k in w}): print(k,'ref',f"{med(r[k]) or 0:.1f} ({len(r[k])})",*[f"| {f[:2]} {med(w[k]) or 0:.1f} ({len(w[k])})" for f,w in zip(sys.argv[2:],W)])
