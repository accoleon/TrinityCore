"""Glacial Tombs by wave: how long each stood, whom it held, share of each dealer's damage that went to tombs in the 7 s after the landing, distances to the widest pair. tombs.py [-v] DB|log ..."""
import sys,math,collections as C,statistics as st;from sides import *
from names import sn
v='-v' in sys.argv;Z=C.defaultdict(list);W=C.defaultdict(list)
for a in [x for x in sys.argv[1:] if x!='-v']:
    for S in ([log(r) for r in LOGS] if a=='log' else keys(a)):
        k='log' if a=='log' else 'blood' if S['route']=='blood' else 'ours'
        T=[x for x in S['taken'] if x[4]==1241464];w=[]
        for x in sorted(T):
            if not w or x[0]-w[-1]>10: w.append(x[0])
        def at(V,t,l=1.5):
            c=[x for x in V if abs(x[0]-t)<=l];return min(c,key=lambda x:abs(x[0]-t)) if c else None
        for t in w:
            t-=2 if a!='log' else 2   # the first tick comes 2 s after the landing
            hold={g:max([x[0] for x in T if x[1]==g and t<=x[0]<t+14] or [t])-t for g in S['members']}
            D=C.defaultdict(lambda:[0,0]);tombs=C.defaultdict(list)
            for x in S['dealt']:
                if t<=x[0]<t+8: D[x[1]][x[3]==246591]+=x[5]
                if x[3]==246591 and t-1<=x[0]<t+16: tombs[x[2]].append(x[0])
            ends=sorted(round(max(q)-t,1) for q in tombs.values());P=[at(S['pos'].get(g,[]),t) for g in S['members']];P=[p for p in P if p]
            wide=max([math.dist(p[1:3],q[1:3]) for p in P for q in P] or [0])
            dead=[d for d,g in S['dead'] if d<=t+8 and t-d<90]
            Z[k]+=ends;W[k].append(max(ends or [0]))
            if v or max(ends or [0])>7.5: print(f"{S['label']:13}{t:7.1f} tombs end {ends} widest {wide:.0f} last tick "+' '.join(f"{S['members'][g][0][:4]}:{x:.0f}" for g,x in hold.items())+' | tomb share '+' '.join(f"{S['members'][g][0][:4]} {q[1]/1e6:.1f}/{sum(q)/1e6:.1f}M" for g,q in D.items())+(' recent dead %d'%len(dead) if dead else ''))
for k in Z: print(k,'waves',len(W[k]),'tomb end median',st.median(Z[k]),'p90',sorted(Z[k])[int(.9*len(Z[k]))],'last of a wave median',st.median(W[k]),'waves with a tomb past 7.9 s',sum(x>7.9 for x in W[k]))
