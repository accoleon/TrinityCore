import sys, collections as C, bisect, math
sys.path.insert(0,'/home/accoleon/wowmidnight-runtime/evidence/i1903pq')
import blood_open as B
for i in "26968381 22980036 aa ab ad ba bc".split():
    d=B.load(i); t=d["tank"]; real={u["key"]:u for u in d["units"] if u["real"] and not u["touch"]}
    ft={}
    for x in d["done"]:
        u=real.get(x[4])
        if u and x[1]==t and x[0]>=u["start"]-.05: ft.setdefault(x[4],(x[0],x[2]))
    cs=[c[0] for c in d["casts"] if c[1]==t and c[2]==43265]; pos=d["pos"][t]; al=lambda s:sum(1 for u in real.values() if u["start"]<s-.05 and (u["death"] or 9e9)>s)
    boss=lambda s:any(b[0]<=s<=(b[1] or 0) for b in d["boss"].values())
    print("==",i,"casts",len(cs),"a minute",round(len(cs)/d["end"]*60,1),"living",len(real))
    for c in cs[:45]:
        if boss(c): continue
        f=[(round(v[0]-c,1)) for v in ft.values() if v[1]==52212 and -.1<=v[0]-c<=10]
        newer=sum(1 for u in real.values() if -.05<=u["start"]-c<=4)
        p=[q for q in pos if c-1.5<=q[0]<=c+1.5]; mv=math.hypot(p[-1][1]-p[0][1],p[-1][2]-p[0][2])/max(.1,p[-1][0]-p[0][0]) if len(p)>1 else -1
        print(f"  {c:.0f} s living {al(c)} new within 4 s {newer} first struck by it {len(f)} at {sorted(f)[:8]} tank speed {mv:.0f}")
