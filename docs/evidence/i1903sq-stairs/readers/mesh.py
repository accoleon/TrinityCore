import struct,sys,math
from collections import deque
f=sys.argv[1]; X,Y=float(sys.argv[2]),float(sys.argv[3]); R=float(sys.argv[4])
b=open(f,'rb').read()[20:]
h=struct.unpack_from('<5iI5i3i2i',b,0); 
pc,vc,ml=h[6],h[7],h[8]
o=100
V=[struct.unpack_from('<3f',b,o+12*i) for i in range(vc)]; o+=12*vc
P=[]
for i in range(pc):
    q=struct.unpack_from('<I6H6HHBB',b,o+32*i); n=q[14]
    P.append((q[1:1+n],q[7:7+n],q[13],q[15]&63))
def adj(i): return [x-1 for x in P[i][1] if x and not x&0x8000]
comp={}
for s in range(pc):
    if s in comp: continue
    dq=deque([s]);comp[s]=s
    while dq:
        i=dq.popleft()
        for j in adj(i):
            if j not in comp: comp[j]=s;dq.append(j)
from collections import Counter
size=Counter(comp.values()); border=Counter(comp[i] for i in range(pc) if any(x&0x8000 for x in P[i][1]))
def inside(p,x,y):
    r=False;vs=[(V[v][2],V[v][0]) for v in p[0]]
    for k in range(len(vs)):
        (x1,y1),(x2,y2)=vs[k],vs[k-1]
        if (y1>y)!=(y2>y) and x<(x2-x1)*(y-y1)/(y2-y1)+x1: r=not r
    return r
print('polys',pc)
for i,p in enumerate(P):
    vs=[(V[v][2],V[v][0],V[v][1]) for v in p[0]]
    cx=sum(v[0] for v in vs)/len(vs);cy=sum(v[1] for v in vs)/len(vs)
    if inside(p,X,Y) or min(math.hypot(v[0]-X,v[1]-Y) for v in vs)<R:
        print(i,'comp',comp[i],'size',size[comp[i]],'border',border[comp[i]],'area',p[3],'in' if inside(p,X,Y) else '',[tuple(round(c,1) for c in v) for v in vs],'adj',adj(i))
