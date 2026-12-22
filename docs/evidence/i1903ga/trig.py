import sys,math
from pathlib import Path
R=Path(__file__).resolve().parent.parent/"i1903dc/ref_spirits.py"
src=R.read_text(); head=src[:src.index("    units = {}\n")]; head=head[:head.index("    dmg = [")].replace("summary = {}","")
sys.argv=["ref_spirits.py","11000565:4166.99:-5071.39","--until","700"]
START={2:14.3,9:15.5,11:14.9,13:13.9,15:15.0,17:13.7,18:14.8,6:17.4,24:15.1,22:16.8,21:15.6,25:14.7,23:16.7,19:17.1,14:16.2,8:24.2,12:17.8,4:21.3,3:20.6}
exec(compile(head+'''    names={a:x["name"] for a,x in actors.items()}
    pl={a for a,x in actors.items() if x["type"]=="Player"}
    T=lambda x:(x["timestamp"]-t0)/1000
    tr={}
    for k in ("Casts","DamageDone","Healing","DamageTaken","Resources"):
        for x in events(code,fid,k,t0-20000,t0+45000,", includeResources: true"):
            who=x.get("sourceID") if x.get("resourceActor")==1 else x.get("targetID")
            if who in pl and "x" in x: tr.setdefault(who,[]).append((T(x),x["y"]/100,-x["x"]/100))
    s=START.get(d["mythic_level"])
    out=[]
    for w_,v in tr.items():
        v.sort()
        if s is None: continue
        a=[p for p in v if p[0]<=s]; b=[p for p in v if p[0]>s]
        if not a or not b: continue
        a=a[-1]; b=b[0]; q=(s-a[0])/(b[0]-a[0]); x=a[1]+(b[1]-a[1])*q; y=a[2]+(b[2]-a[2])*q
        out.append((round(math.hypot(x-4297,y+4982.3)),round(math.hypot(x-4288.7,y+4958.5)),round(x),round(y),round(b[0]-a[0],1)))
    print(f"+{d['mythic_level']} start {s}: (to bush, to perch, x, y, gap s)",sorted(out)[:4])
''',"u","exec"))
