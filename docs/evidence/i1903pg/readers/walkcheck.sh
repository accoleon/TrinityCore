cd /home/accoleon/wowmidnight
# boss places, tank spots, pull spots, throw ends (19.4 yd from the boss) of the five lines, and the walk between
python3 - > /tmp/pts.lst <<'P'
import math
S=[(5006.5,-4835.0),(4996.5,-4843.0),(4991.5,-4849.5),(4985.5,-4854.0),(4980.5,-4857.0)]
side=math.atan2(S[-1][1]-S[0][1],S[-1][0]-S[0][0]); st=5.9; P=[(x-math.cos(side)*st,y-math.sin(side)*st) for x,y in S]
prev=(5016,-4846); tank=(4996,-4851); z=-23.4
def w(a,b,n): print(f"{n}|bots walkcheck Viadokpg {a[0]:.1f} {a[1]:.1f} {z} {b[0]:.1f} {b[1]:.1f} {z}")
for i,(p,s) in enumerate(zip(P,S)):
    a=math.atan2(p[1]-prev[1],p[0]-prev[0]); pull=(p[0]+math.cos(a)*10.9,p[1]+math.sin(a)*10.9)
    w(tank,pull,f"line{i+1} tank to its pull spot"); w(pull,s,f"line{i+1} pull spot to the guide spot"); w(prev,p,f"line{i+1} boss to its place")
    e=(p[0]+math.cos(side)*19.4,p[1]+math.sin(side)*19.4); w(s,e,f"line{i+1} the throw's end")
    print(f"{i+1} place {p[0]:.1f} {p[1]:.1f}|bots navpath Viadokpg {s[0]} {s[1]} {z}")
    for d in range(0,360,45):
        r=math.radians(d); w(p,(p[0]+math.cos(r)*40,p[1]+math.sin(r)*40),f"line{i+1} ray {d}")
    prev=p; tank=s
w((4999,-4852),(5014,-4822),"differences file's first point")
P
while IFS='|' read -r n l; do echo "## $n"; tools/observe/observe i1903pg console "$l"; done < /tmp/pts.lst
