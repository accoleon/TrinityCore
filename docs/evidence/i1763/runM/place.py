import math
W=(205.824,-0.182379); R=62.0; L=6.1; GAP=1.6
north=[(40.5,64.5,3),(74.5,85.0,1),(93.0,103.5,1),(126.5,132.5,1),(136.5,156.0,2)]
segs=north+[(360-b,360-a,n) for a,b,n in north]
pts=[]
for a,b,n in segs:
    mid=(a+b)/2; pitch=math.degrees((L+GAP)/R)
    for i in range(n):
        d=mid+(i-(n-1)/2)*pitch
        x=W[0]+R*math.cos(math.radians(d)); y=W[1]+R*math.sin(math.radians(d))
        o=math.atan2(W[1]-y,W[0]-x)%(2*math.pi)
        pts.append((d,x,y,o))
pts.sort()
for d,x,y,o in pts: print(f"{d:6.1f} {x:.2f} {y:.2f} {o:.4f}")
print(len(pts))
