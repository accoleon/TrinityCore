import sys; sys.path.insert(0,'rd')
from common import *
from sec import pos,near
src=open('rd/where.py').read().split('print(" " * 11')[0]; sys.argv=[sys.argv[0],'db/jo.sqlite','5',sys.argv[1]]; exec(src)
H=C.defaultdict(C.Counter)
for n,P in O.items():
    a,b=ours(P,'tank'); T=pos(P)['tank']; S=[(t,float(u[1]),float(u[2])) for t,d,U in P['pack'] for u in U if u[0]==str(SPIRIT)]
    row=''
    for i in range(0,40):
        p,q=near(T,i+.5),near(S,i+.5); ch=a[i-LO] if i-LO<len(a) else ' '
        y=((p[1]-q[1])**2+(p[2]-q[2])**2)**.5 if p and q else 99
        H['S' if ch in 'Ss' else 'none' if ch=='.' else 'other'][min(int(y),15)]+=1; row+=f'{ch}{min(int(y),99):<3}'
    print(n,row[:160])
for k in H: print(k,sorted(H[k].items()))
