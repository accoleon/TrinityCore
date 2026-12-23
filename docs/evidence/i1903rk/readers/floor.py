"""floor.py: the Sentinel's floor as its script has it (`BlizzardEdge`) and the row's circle; out(x,y): yards past the edge, 0 inside."""
import re,math
SRC=__file__.split('/docs/evidence/')[0]+'/src/server/scripts/QuelThalas/DenOfNalorakk/boss_sentinel_of_winter.cpp'
t=open(SRC).read(); t=t[t.index('BlizzardEdge ='):]; t=t[:t.index('};')+2]
E=[(float(a),float(b)) for a,b in re.findall(r'\{\s*(-?[\d.]+)f,\s*(-?[\d.]+)f\s*\}',t)]
C,R=(4582.0,-5210.0),29.0
def inside(x,y):
    r=False; j=len(E)-1
    for i in range(len(E)):
        (ax,ay),(bx,by)=E[i],E[j]
        if (ay>y)!=(by>y) and x<(bx-ax)*(y-ay)/(by-ay)+ax: r=not r
        j=i
    return r
def edge(x,y):
    best=1e9
    for i in range(len(E)):
        (ax,ay),(bx,by)=E[i-1],E[i]; l=(bx-ax)**2+(by-ay)**2; f=max(0,min(1,((x-ax)*(bx-ax)+(y-ay)*(by-ay))/l)) if l else 0
        best=min(best,math.hypot(x-ax-f*(bx-ax),y-ay-f*(by-ay)))
    return best
def out(x,y): return 0 if inside(x,y) else edge(x,y)
def sout(x,y): return edge(x,y)*(-1 if inside(x,y) else 1)
if __name__=='__main__':
    print(len(E)); 
    for d in range(0,360,15):
        a=math.radians(d); r=0
        while inside(C[0]+r*math.cos(a),C[1]+r*math.sin(a)): r+=0.25
        print(d,'edge at',r,'yd; the circle ends at 29')
