"""tank.py KEY FROM TO: the tank's speed each half second, its casts, and the walk's rows."""
import sys,pickle,json,math
K,A,Z=sys.argv[1],float(sys.argv[2]),float(sys.argv[3]); SN={}
for l in open("work/spells.tsv"): a,b=l.rstrip("\n").split("\t"); SN[int(a)]=b
ev=pickle.load(open(f"work/{K}.pkl","rb"))["ev"]; last=None; L=[]
for t,m,f,x,y,p in ev:
    if m!="Blood" or not A-1<=t<Z: continue
    if f=="pull.stand_pack":
        v=0 if not last else math.hypot(p["tank_x"]-last[1],p["tank_y"]-last[2])/max(.01,t-last[0]); last=(t,p["tank_x"],p["tank_y"])
        L.append((t,f"   v {v:4.1f} ({p['tank_x']:.0f},{p['tank_y']:.0f}) fight {p['fighting']} near {p['near']} hp {p['tank_hp_pct']:.0f} mot {p['tank_motion']} cast {SN.get(p['tank_cast'],p['tank_cast'])} chan {p['tank_channel']} holds {p['cast_holds']}"))
    elif f=="pull.chain" and p["result"] not in("party_approach","member_wait"): L.append((t,"CHAIN "+str({k:(round(v,1) if isinstance(v,float) else v) for k,v in p.items() if k not in("group","instance_id","chain")})[:230]))
    elif f in("pull.approach","pull.walk_plan","owner.claim","owner.refused","rotation.cast","cooldown.cast","knockback.started","encounter.move_ability","avoid.hazard","target.assist","shelter.target","shelter.hold"): L.append((t,f+" "+str({k:(round(v,1) if isinstance(v,float) else v) for k,v in p.items() if k not in("group","instance_id","chain")})[:200]))
    elif f=="rotation.cast_verified": L.append((t,"cast "+SN.get(p.get("spell"),str(p.get("spell")))))
for t,s in L: print(f"{t:.1f} {s}")
