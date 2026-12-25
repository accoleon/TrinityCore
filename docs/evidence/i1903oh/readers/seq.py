import sys; from d import *
name,a,b=sys.argv[2],float(sys.argv[3]),float(sys.argv[4])
k=[k for k in keys() if k['name']==name][0]; T=[g for g in k['M'] if k['M'][g][2]=='tank'][0]
for e in sorted(ev(k,['cast_verified','cast_unverified','idle','cast','order','tank_relief','out_of_melee','defensive','gate','cone','order_result','assist','tank_pack','cast_failed'],a,b,T),key=lambda e:e[0]):
    p=e[5]; f=e[2]+'.'+e[3]
    print('%.2f'%e[0],f,{x:(round(v,1) if isinstance(v,float) else v) for x,v in p.items() if x in('spell','what','gate','read_ms','power_before','power_after','kind','state','reason','why','s','ms','idle_ms','target','cast_distance','line','answer','now_pct','ahead_pct','out_s','before','after','charges')})
