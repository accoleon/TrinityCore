import sys
from common import *
suf,a,b=sys.argv[1],float(sys.argv[2]),float(sys.argv[3]); skip=set((sys.argv[4] if len(sys.argv)>4 else '').split(','))
who=sys.argv[5] if len(sys.argv)>5 else None
for P in parties():
    if P.suf!=suf: continue
    for t,g,x,y,f,ty,p in P.c.execute(f"select t,guid,x,y,feature,type,payload from event where run_id=? and guid in({P.q}) and t between ? and ? order by t,id",(P.run,P.o+a*1000,P.o+b*1000)):
        n=P.names[g][:4]
        if f in('damage','heal','aura','rotation','resource','threat','cast','spell') or f in skip or (who and n not in who.split(',')) or ty in('stand_pack',): continue
        d=L(p); [d.pop(k,None) for k in('group','instance_id')]
        print(f"{(t-P.o)/1000:.1f} {n} ({x or 0:.0f},{y or 0:.0f}) {f}.{ty} {json.dumps(d)[:int(sys.argv[6]) if len(sys.argv)>6 else 230]}")
