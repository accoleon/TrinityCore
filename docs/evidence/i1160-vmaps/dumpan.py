import math, collections, sys
exec(open('/tmp/rawmodel.py').read())
mid=0.5*64*533.33333333
pos=(17300.80859375, 14972.1865234375, 77.33799743652344); rot=(0.0,68.5,0.0)
R=rotZYX(math.radians(rot[1]),math.radians(rot[0]),math.radians(rot[2]))
def W(v):
    p=[sum(R[i][k]*v[k] for k in range(3))+pos[i] for i in range(3)]
    return (mid-p[0], mid-p[1], p[2])
box=[float(x) for x in sys.argv[2:8]] if len(sys.argv)>7 else (-188,-166,2162,2192,96,112)
stat=collections.Counter(); ex=[]
for line in open(sys.argv[1]):
    if not line.startswith('T '): continue
    a=line.split(); gi=int(a[1]); f1=int(a[3],16); f2=int(a[4],16)
    v=[tuple(map(float,a[5+3*k:8+3*k])) for k in range(3)]
    w=[W(x) for x in v]
    c=[sum(q[i] for q in w)/3 for i in range(3)]
    if not (box[0]<c[0]<box[1] and box[2]<c[1]<box[3] and box[4]<c[2]<box[5]): continue
    u=[w[1][k]-w[0][k] for k in range(3)]; t=[w[2][k]-w[0][k] for k in range(3)]
    n=(u[1]*t[2]-u[2]*t[1], u[2]*t[0]-u[0]*t[2], u[0]*t[1]-u[1]*t[0]); L=math.sqrt(sum(x*x for x in n)) or 1
    ang=math.degrees(math.acos(min(1,abs(n[2])/L))); up=n[2]>0
    render=(f1&0x20) and not (f1&0x04); coll=bool(f1&0x08) or bool(render)
    kind='gentle_up' if ang<56 and up else 'gentle_down' if ang<56 else 'steep'
    stat[(gi, hex(f1), 'COLL' if coll else 'skip', kind)]+=1
    ex.append((round(c[2],1),round(c[0],1),round(c[1],1),gi,hex(f1),coll,kind,round(ang)))
for k,v in sorted(stat.items()): print(k,v)
if '-v' in sys.argv:
    for e in sorted(ex): print(e)
