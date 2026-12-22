"""tl.py DB RUN TAG FROM TO ROLE...: a pull's movement and stand events with the raw times (first pull of the party)."""
import sys,json
sys.path.insert(0,__import__("os").path.dirname(__import__("os").path.abspath(__file__)))
from ours import load,role
tag,a,b=sys.argv[3],float(sys.argv[4]),float(sys.argv[5]); R=sys.argv[6:]
p=[p for p in load(sys.argv[1],int(sys.argv[2]),"Nalorakk") if p["tag"]==tag][0]
SK=("Combat.damage","Combat.heal","Combat.rotation","Movement.owner")
for t,g,k,ty,x,y,d in p["ev"]:
    r=role(p,g)
    if not a<=t<=b or (R and r not in R): continue
    if k in SK and not (ty=="taken" and d.get("spell") in(1297793,1297797,1242887,1243408,1255577)): continue
    s=" ".join(f"{q}={v if not isinstance(v,float) else round(v,1)}" for q,v in d.items() if q in("why","kind","spell","spot_x","spot_y","dest_x","dest_y","spot_yd","what","source","chosen","safe","damage","original","off_rad","centre_yd","boss_x","boss_y","boss_facing","slot","hazard_yd","hazard_x","hazard_y","end","rule","reason","detoured","victim_yd","hit_in_ms","yd","path_ok","arena_yd","radius","name"))
    print(f"{t:6.2f} {r:5} ({x:.0f},{y:.0f}) {k.split('.')[1]}.{ty} {s}")
