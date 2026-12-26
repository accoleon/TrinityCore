from common import *
k=next(i for i,v in KEYS.items() if v[0]==sys.argv[2]); lo,hi=float(sys.argv[3]),float(sys.argv[4]); sp=[int(x) for x in sys.argv[5].split(',')]; skip=set((sys.argv[6] if len(sys.argv)>6 else '').split(',')); _,run,inst,s,e=KEYS[k]
for t,g,f,ty,p in c.execute(f"select t,guid,feature,type,payload from event_row where run_id=? and t between ? and ? and guid in ({','.join(str(g) for x in sp for g in guids(k,x))}) order by t",(run,s+int(lo*1000),s+int(hi*1000))):
    if ty not in skip: print(f"{(t-s)/1000:.2f} {SPEC[MEMBERS[g][2]][:4]} {f}.{ty} {p[:300]}")
