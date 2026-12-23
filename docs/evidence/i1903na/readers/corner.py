"""corner.py: how near a standing creature a puller comes that turns to its next waypoint ARRIVE yards early, at worst, in key ab at 130 s:
the detour (4251,-5186) -> (4185,-5171) past Spirit of Hunger 11000593 at (4249,-5166), aggro 16.5 yd."""
from math import hypot,cos,sin,pi
def dist(p,a,b):
    dx,dy=b[0]-a[0],b[1]-a[1]; t=max(0,min(1,((p[0]-a[0])*dx+(p[1]-a[1])*dy)/(dx*dx+dy*dy))); return hypot(a[0]+t*dx-p[0],a[1]+t*dy-p[1])
S,A,B=(4249,-5166),(4251,-5186),(4185,-5171)
print('planned line',round(dist(S,A,B),1),'yd; seen at contact',round(hypot(4242-S[0],-5180+5166),1),'yd at (4242,-5180)')
for r in (3.0,1.0): print('arrival',r,'yd: nearest',round(min(dist(S,(A[0]+r*cos(k*pi/36),A[1]+r*sin(k*pi/36)),B) for k in range(72)),1),'yd')
