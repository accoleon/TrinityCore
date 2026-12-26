from common import *
k=next(i for i,v in KEYS.items() if v[0]==sys.argv[2]); lo,hi=float(sys.argv[3]),float(sys.argv[4]); _,run,inst,s,e=KEYS[k]
want={"defensive_forecast","defensive_hold","defensive_order","defensive_worth","external_wait","external_cast","order","cast_refused","blow_heal","cooldown_plan","guard_window","projection","nothing","cast"}
for t,g,f,ty,p in c.execute(f"select t,guid,feature,type,payload from event_row where run_id=? and t between ? and ? and guid in ({','.join(map(str,guids(k)))}) order by t",(run,s+int(lo*1000),s+int(hi*1000))):
    if ty in want and (len(sys.argv)<6 or SPEC[MEMBERS[g][2]] in sys.argv[5].split(',')) : print(f"{(t-s)/1000:.2f} {SPEC[MEMBERS[g][2]][:4]} {f}.{ty} {p[:330]}")
