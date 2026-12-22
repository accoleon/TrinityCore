import sys,math
from pathlib import Path
R=Path(__file__).resolve().parent.parent/"i1903dc/ref_spirits.py"
src=R.read_text(); head=src[:src.index("    units = {}\n")]; head=head[:head.index("    dmg = [")].replace("summary = {}","")
sys.argv=["ref_spirits.py","11000565:4166.99:-5071.39","--until","700"]
exec(compile(head+'''    names={a:x["name"] for a,x in actors.items()}; st=[a for a,x in actors.items() if x.get("gameID")==245752]
    pl={a for a,x in actors.items() if x["type"]=="Player"}
    T=lambda x:(x["timestamp"]-t0)/1000
    cs=events(code,fid,"Casts",t0,f["endTime"],", includeResources: true")
    use=[(round(T(x),1),x["abilityGameID"],round(x.get("y",0)/100),round(-x.get("x",0)/100)) for x in cs if x["type"]=="cast" and x.get("abilityGameID") in (1239001,1239300,1239040,1239227)]
    print(f"##### +{d['mythic_level']} {d['run_id']} uses",use)
    ec=[x for x in events(code,fid,"Casts",t0,t0+130000,", hostilityType: Enemies, includeResources: true") if x.get("sourceID") in st and x.get("abilityGameID")==1239394 and x["type"]=="begincast"]
    # player positions 0-40 s
    pos=[(T(x),names[x["sourceID"]],x["y"]/100,-x["x"]/100) for x in cs if x.get("sourceID") in pl and "x" in x and x.get("resourceActor")==1 and T(x)<60]
    dd=events(code,fid,"DamageDone",t0,t0+60000,", includeResources: true")
    pos+=[(T(x),names[x["sourceID"]],x["y"]/100,-x["x"]/100) for x in dd if x.get("sourceID") in pl and "x" in x and x.get("resourceActor")==1]
    pos.sort()
    near=[]
    for R_ in (60,50,45,40,35,30,25,20,15,10):
        h=[p for p in pos if math.hypot(p[2]-4297,p[3]+4982.3)<=R_]
        near.append(f"{R_}:{h[0][0]:.1f}" if h else f"{R_}:-")
    nearp=[]
    for R_ in (50,45,40,35,30,25,20,15):
        h=[p for p in pos if math.hypot(p[2]-4288.7,p[3]+4958.5)<=R_]
        nearp.append(f"{R_}:{h[0][0]:.1f}" if h else f"{R_}:-")
    print("   scavenge begins",[round(T(x),1) for x in ec],"| first player within R of bush",' '.join(near),"| of perch",' '.join(nearp))
''',"u","exec"))
