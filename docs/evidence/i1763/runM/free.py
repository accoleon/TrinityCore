import sys, math
R=float(sys.argv[1]) if len(sys.argv)>1 else 62.0
sys.argv=[sys.argv[0]]
exec(open("/home/accoleon/wowmidnight/stacks/active/i1763m/tree/docs/evidence/i1763/runD/radial.py").read().split("for x, y in")[0])
def ok(deg):
    a=math.radians(deg)
    for dr in (-2.2,-1,0,1,2.2):
        r=R+dr
        L=[z for z in layers(WELL[0]+r*math.cos(a),WELL[1]+r*math.sin(a)) if 528<z<536]
        if not L or abs(L[-1]-530.1)>0.4: return False
    return True
segs=[];cur=None
d=20.0
while d<=340:
    if ok(d):
        if cur is None: cur=[d,d]
        else: cur[1]=d
    else:
        if cur: segs.append(cur); cur=None
    d+=0.5
if cur: segs.append(cur)
for s in segs:
    arc=math.radians(s[1]-s[0])*R
    print(f"{s[0]:6.1f}-{s[1]:6.1f}  arc {arc:5.1f} yd")
