from common import *
import sys
for P in parties():
    if P.o is None: continue
    eng=P.ev("feature='pull' and type='engaged'"); ek={}
    dth=P.ev("feature='death' and type='died'")
    tk=P.ev("feature='damage' and type='taken'"); tt=[r[0] for r in tk]
    ph=P.ev("feature='shelter' and type='phase'")
    killed={}
    for t,g,x,y,ty,p in P.ev("feature='pull' and type='kill'"): killed[p['guid']]=t
    pos=[(r[0],r[1],r[2],r[3]) for r in P.c.execute(f"select t,guid,x,y from event where run_id=? and guid in({P.q}) and t between ? and ? and x is not null order by t",(P.run,P.o,P.e))]
    pt=[r[0] for r in pos]
    def at(g,t):
        i=bisect.bisect(pt,t)-1
        while i>=0:
            if pos[i][1]==g: return pos[i][2],pos[i][3]
            i-=1
    print(f"=== {P.set} {P.suf}: Sentinel {('at %d s'%((P.sp-P.o)/1000)) if P.sp else 'never, window %d s'%((P.e-P.o)/1000)}")
    dead=set(); last=0
    for t,g,x,y,ty,p in dth:
        i,j=bisect.bisect_left(tt,t-6000),bisect.bisect_right(tt,t+100)
        a=collections.Counter(); n=collections.Counter(); hp0=None
        for r in tk[i:j]:
            if r[1]!=g: continue
            q=r[5]
            if hp0 is None: hp0=(q['hp']+q['damage'])/q['max_hp']*100
            k=(q['source'] if q['source_entry'] else 'self',q['spell'] or 'melee'); a[k]+=q['damage']/q['max_hp']*100; n[k]+=1
        active=collections.Counter()
        i2=bisect.bisect_left(tt,t-6000)
        gs={}
        for r in tk[i2:j]:
            if r[5]['source_entry']: gs[r[5]['source_guid']]=r[5]['source']
        for (nm) in gs.values(): active[nm]+=1
        E=[(e[5]['guid'],route.get(e[5]['spawn_id'],0),e[5]['name']) for e in eng if t-90000<e[0]<=t and killed.get(e[5]['guid'],9e15)>t]
        rp=collections.Counter(r for r in {(a_,b_) for a_,b_,_ in E})
        tp=at(P.tank,t); w=[f for f in ph if f[0]<=t]
        wind=''
        if w:
            f=w[-1]; dt=t-f[0]; q=f[5]; wind=f"{q.get('phase',q.get('result'))} wind in {(q.get('ms_until_wind',0)-dt)/1000:.0f} calm in {(q.get('ms_until_calm',0)-dt)/1000:.0f}"
        nw = t-last>60000; last=t
        print(f"{'--' if nw else '  '} {(t-P.o)/1000:5.0f} {P.names[g][:4]} ({x:.0f},{y:.0f}) tank {'' if tp is None else round(((tp[0]-x)**2+(tp[1]-y)**2)**.5)} yd hp6={hp0 and round(hp0)} | "+'; '.join(f"{k[0]} {k[1]} {v:.0f}%x{n[k]}" for k,v in a.most_common(4))+f" | fighting {dict(collections.Counter(f'{nm}/{r}' for _,r,nm in set(E)))} | {wind}")
