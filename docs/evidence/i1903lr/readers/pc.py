from lib import *
B=pickle.load(open("work/bloodpl.pkl","rb")); D=raw("Blood"); s0=D["s0"]; r=run("Blood"); A=D["actors"]
ids={192058:"Capacitor",51490:"Thunderstorm",1856:"Vanish",114018:"Shroud",115834:"ShroudParty",408:"Kidney",443425:"SWMomentum",79206:"SWG",382508:"Planned",198103:"EarthEle",118905:"StaticCharge",1784:"Stealth",11327:"VanishBuff",185422:"DanceBuff",1279819:"PrimBond",114893:"stone",280719:"Secret",121471:"Blades",185313:"Dance"}
E=sorted((e for e in B["Casts"] if e["type"]=="cast" and e.get("abilityGameID") in ids),key=lambda e:e["timestamp"])
beg=[(b[0],b[1],b[2]) for b in r["begins"]]
for e in E:
    s=e["abilityGameID"]; 
    if s in (408,280719,121471,185313): continue
    t=(e["timestamp"]-s0)/1e3
    src=A.get(e["sourceID"],{}).get("subType")
    on=[f"{b[1][0]}:{r['abil'].get(b[2])}-{t-b[0]:.1f}" for b in beg if 0<=t-b[0]<=4 and not any(c[1]==b[1] and c[2]==b[2] and b[0]<c[0]<t for c in r["casts"])]
    kick=[(round(k[0]-t,1),k[2]) for k in r["kicks"] if 0<=k[0]-t<=3.5]
    near={}
    print(f"{t:7.1f} {src} {ids[s]} casting:{on} stops:{kick}")
print(C.Counter((A.get(e['targetID'],{}).get('subType'),ids[e['abilityGameID']],e['type']) for e in B["Buffs"] if e.get("abilityGameID") in ids))
van=[(e["timestamp"]-s0)/1e3 for e in E if e["abilityGameID"]==1856]
for v in van:
    print("vanish",round(v,1),[(ids.get(e['abilityGameID']) or e['abilityGameID'],round((e['timestamp']-s0)/1e3-v,1)) for e in B["Casts"] if A.get(e['sourceID'],{}).get('subType')=='Rogue' and -5<(e['timestamp']-s0)/1e3-v<6 and e['type']=='cast' and e['abilityGameID']!=1])
