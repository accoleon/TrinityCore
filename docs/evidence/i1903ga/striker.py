"""All 245752 events in stored runs: casts by/on, positions, auras, first seen."""
import sys
from pathlib import Path
R=Path(__file__).resolve().parent.parent/"i1903dc/ref_spirits.py"
src=R.read_text(); head=src[:src.index("    units = {}\n")]; head=head[:head.index("    dmg = [")].replace("summary = {}","")
sys.argv=["ref_spirits.py","11000565:4166.99:-5071.39","--until","700"]
exec(compile(head+'''    st=[a for a,x in actors.items() if x.get("gameID")==245752]
    names={a:x["name"] for a,x in actors.items()}
    T=lambda x:(x["timestamp"]-t0)/1000
    P=lambda x: f"({x['y']/100:.0f},{-x['x']/100:.0f})" if 'x' in x else ''
    print(f"##### +{d['mythic_level']} {d['run_id']}")
    e3=min(f["endTime"],t0+400000)
    rows=[]
    for x in events(code,fid,"Casts",t0,e3,", hostilityType: Enemies, includeResources: true"):
        if x.get("sourceID") in st: rows.append((T(x),f"BY {x['type']} {x.get('abilityGameID')} -> {names.get(x.get('targetID'))} {P(x)} inst{x.get('sourceInstance',0)}"))
    for x in events(code,fid,"Casts",t0,min(e3,t0+90000),", includeResources: true"):
        if x.get("targetID") in st: rows.append((T(x),f"ON {x['type']} {x.get('abilityGameID')} by {names.get(x.get('sourceID'))} ra{x.get('resourceActor')} {P(x)}"))
        if x.get("abilityGameID")==1239001: rows.append((T(x),f"BERRY {x['type']} by {names.get(x.get('sourceID'))} {P(x)}"))
    for x in events(code,fid,"Debuffs",t0,e3,", hostilityType: Enemies"):
        if x.get("targetID") in st and x.get("abilityGameID") in (6770,217832,115078,107570,118,51514,2637): rows.append((T(x),f"AURA {x['type']} {x.get('abilityGameID')} by {names.get(x.get('sourceID'))}"))
    for x in events(code,fid,"Buffs",t0,e3,", hostilityType: Enemies"):
        if x.get("targetID") in st: rows.append((T(x),f"BUFF {x['type']} {x.get('abilityGameID')}"))
    for x in events(code,fid,"Interrupts",t0,e3):
        if x.get("targetID") in st: rows.append((T(x),f"INTERRUPT {x.get('abilityGameID')} of {x.get('extraAbilityGameID')}"))
    seen=0
    for r in sorted(rows):
        if r[0]>150 and seen>40: break
        if 'ON ' in r[1] and seen>25: continue
        seen+=1; print(f"  {r[0]:6.1f} {r[1]}")
''',"striker","exec"))
