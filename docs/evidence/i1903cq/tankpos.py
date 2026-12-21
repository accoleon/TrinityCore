import importlib.machinery, importlib.util, math, sys
p="/home/accoleon/wowmidnight/tools/mplus-compare/mplus-compare"
l=importlib.machinery.SourceFileLoader("mc",p); s=importlib.util.spec_from_loader("mc",l); mc=importlib.util.module_from_spec(s); sys.modules["mc"]=mc; l.exec_module(mc)
wc=mc.WclCache(mc.runtime_root()/"cache"/"warcraftlogs"); ref=mc.resolve_ref("26582959",wc)
pl=ref.players(); actors,_=ref.master(); pos=ref.positions()
tank=[a for a,v in pl.items() if v.get("role")=="tank"][0]
tk=f"{tank}.0"; print("tank",pl[tank], "samples", len(pos.get(tk,[])))
T0,T1=float(sys.argv[1]),float(sys.argv[2])
hostile=[k for k in pos if int(k.split('.')[0]) not in pl and actors.get(int(k.split('.')[0]),{}).get("type")=="NPC"]
def at(k,t):
    return ref.near(k,t,0.6)
prev=None
for i in range(int((T1-T0)*2)+1):
    t=T0+i*0.5
    tp=at(tk,t)
    if not tp: continue
    mobs=[]
    for k in hostile:
        m=at(k,t)
        if m and m[4]>0: mobs.append(m)
    near=[m for m in mobs if math.dist(m[1:3],tp[1:3])<=30]
    if not near: line="no mobs"
    else:
        cx=sum(m[1] for m in near)/len(near); cy=sum(m[2] for m in near)/len(near)
        dpk=math.dist((cx,cy),tp[1:3]); ang=math.atan2(cy-tp[2],cx-tp[1])
        face=tp[3]; off=(math.degrees(ang-face)+180)%360-180
        spread=sum(math.dist(m[1:3],(cx,cy)) for m in near)/len(near)
        w8=sum(1 for m in near if math.dist(m[1:3],tp[1:3])<=8)
        behind=sum(1 for m in near if abs((math.degrees(math.atan2(m[2]-tp[2],m[1]-tp[1])-face)+180)%360-180)>90 and math.dist(m[1:3],tp[1:3])<=8)
        line=f"mobs {len(near):2d} w8 {w8:2d} behind {behind:2d} spread {spread:5.1f} centroid {dpk:5.1f}yd at {off:+5.0f}deg"
    mv=""
    if prev: 
        d=math.dist(prev[1:3],tp[1:3]); 
        if d>0.3:
            hd=math.atan2(tp[2]-prev[2],tp[1]-prev[1]); rel=(math.degrees(hd-tp[3])+180)%360-180
            mv=f"move {d/0.5:4.1f}yd/s dir {rel:+5.0f}deg vs facing"
    prev=tp
    print(f"{t:6.1f} tank ({tp[1]:7.1f},{tp[2]:7.1f}) face {math.degrees(tp[3]):5.0f} {line} {mv}")
