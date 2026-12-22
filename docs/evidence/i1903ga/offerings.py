from pathlib import Path
import sys
R=Path(__file__).resolve().parent.parent/"i1903dc/ref_spirits.py"
src=R.read_text(); head=src[:src.index("    units = {}\n")]; head=head[:head.index("    dmg = [")].replace("summary = {}","")
sys.argv=["ref_spirits.py","11000565:4166.99:-5071.39","--until","700"]
exec(compile(head+'''    from collections import Counter
    names={a:(x["name"],x.get("gameID")) for a,x in actors.items()}; T=lambda x:(x["timestamp"]-t0)/1000
    if d["mythic_level"] in (5,16,24,8): 
      c=Counter()
      for h in ("Friendlies","Enemies"):
        for x in events(code,fid,"Casts",t0-10000,f["endTime"],", hostilityType: "+h+", includeResources: true"):
          g=x.get("abilityGameID",0)
          if 1238300<=g<=1239600 or g in (1279403,): c[(h,g,x["type"])]+=1; 
          if g in (1239300,1239040,1239227,1239352,1239001,1239490) : print(d["mythic_level"],round(T(x),1),x["type"],g,names.get(x.get("sourceID")),names.get(x.get("targetID")),round(x.get("y",0)/100),round(-x.get("x",0)/100))
      print(d["mythic_level"],c)
      print([ (n) for n in names.values() if n[1] in (245752,244941,245750,245716,245638,245698)])
''',"u","exec"))
