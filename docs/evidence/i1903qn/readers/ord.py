import sys,json; sys.path.insert(0,'r'); import mj
s,p,a,b,who=sys.argv[1],sys.argv[2],float(sys.argv[3]),float(sys.argv[4]),sys.argv[5]
P=next(mj.load("h/"+s,[p])); g=next(k for k in P['mem'] if P['mem'][k]==who)
for x in P['ev']:
    if a<=x[0]<=b and x[1]==g and (x[2],x[3]) in (('controller','order'),('controller','defensive_hit'),('controller','external_wait'),('rotation','defensive_order'),('rotation','cast_verified'),('rotation','cast_refused'),('rotation','cast'),('heal','cast'),('death','died'),('death','revived'),('timeline','deadly'),('timeline','defensive')):
        d={k:(round(v,1) if isinstance(v,float) else v) for k,v in x[4].items() if v not in ('',0,None,False,-1) and k not in('party','bot','spell_name','target_guid','member','attempt')}
        print(f"{x[0]:.2f}",x[2][:4]+'.'+x[3],json.dumps(d)[:330])
