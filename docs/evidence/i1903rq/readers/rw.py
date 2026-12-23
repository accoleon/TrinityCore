import ev,sys
k,sp,a,b=sys.argv[1],sys.argv[2],float(sys.argv[3]),float(sys.argv[4]); ex=sys.argv[5] if len(sys.argv)>5 else "subsystem||'.'||feature not in ('Combat.damage','Combat.heal','Combat.metrics','Debug.perf')"
D=('instance','run','party','boss','use_type','use_entry','bot','map','instance_id','group','target_guid','attempt','replaces')
for t,s,n,by,x,y,z,p in ev.rows(k,ex,a,b):
    if sp!='all' and not s.startswith(sp): continue
    p={a:(round(b,1) if isinstance(b,float) else b) for a,b in p.items() if a not in D and b not in('',None)}
    print(f"{t:7.1f} {s[:4]:4} {n} ({x:.0f},{y:.0f}) {str(p)[:int(sys.argv[6]) if len(sys.argv)>6 else 260]}")
