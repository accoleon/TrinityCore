# positions of 245145 over time from stand_pack units and damage rows, + every row naming the spells
import sys,json,re
sys.path.insert(0,'r')
import mj
d,s,a,b=sys.argv[1],sys.argv[2],float(sys.argv[3]),float(sys.argv[4])
P=next(mj.load(d,[s])); last=-9
for e in P["ev"]:
    if not a<=e[0]<=b: continue
    z=e[4]
    if e[2:4]==("timeline","enemy_cast") or e[2:4]==("timeline","enemy_cast_begin"):
        if z.get("caster_entry")==245145: print(f"{e[0]:.1f} {e[3]} {json.dumps({k:v for k,v in z.items() if k in('caster_guid','spell','spell_name','x','y','z','target_name','target_yd','target','caster_x','caster_y')})}")
    if e[2:4]==("pull","stand_pack") and e[0]-last>2:
        u=[x for x in (z.get("units") or "").split(";") if x.startswith("245145")]
        if u: last=e[0]; print(f"{e[0]:.1f}   tank({z['tank_x']:.0f},{z['tank_y']:.0f}) {u} far={z.get('far')}")
