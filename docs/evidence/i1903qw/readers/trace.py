import sys,collections as C,math
sys.path.insert(0,'/tmp/qw/x/r'); import mj
s,a,b=sys.argv[1],float(sys.argv[2]),float(sys.argv[3]); skip=set((sys.argv[4] if len(sys.argv)>4 else '').split(','))
P=next(mj.load('/tmp/qw/qr/p',[s])); mem=P['mem']; seen=C.Counter()
NO={'damage','heal','rotation','metrics','cooldown','timeline','target','resource','facing','threat','spacing','cc','kick'}|skip
DROP={'instance','instance_id','party','bot_guid','group','order_id','target_guid','attempt','replaces','map','guid','difficulty','route_name'}
last=None
for e in P['ev']:
    if not a<=e[0]<=b or e[2] in NO or (e[2],e[3]) in (('controller','external_wait'),('owner','claim'),('owner','release'),('owner','refused')) : continue
    d=e[4]
    if e[2]=='controller' and e[3]=='order' and d.get('kind') in('soak','kick','defensive','external','group_cooldown','target','dispel','interrupt'): continue
    pay={k:(round(v,1) if isinstance(v,float) else v) for k,v in d.items() if k not in DROP and v not in('',0,None,False)}
    key=(e[1],e[2],e[3],str({k:v for k,v in pay.items() if not isinstance(v,(int,float))}))
    if key==last: continue
    last=key
    print(f"{e[0]:.1f} {(mem.get(e[1]) or '-')[:4]} {e[2]}.{e[3]} ({e[5] and round(e[5])},{e[6] and round(e[6])})",str(pay)[:330])
