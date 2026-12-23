import sys; sys.path.insert(0,'/tmp/rc/ev/i1903qz/readers'); import mj
W=[('ba',1,164),('bb',1,164),('bc',1,99),('bc',2,140),('bd',1,164)]
for s,n,T in W:
    P=next(mj.load('/tmp/rc/pz',[s])); x=[x for x in P["enc"] if x[0]=="Nalorakk"][n-1]
    hl=[g for g,q in P['mem'].items() if q=='Holy'][0]
    print('=====',s,n,T)
    for e in P['ev']:
        t=e[0]-x[1]; y=e[4]
        if not(T-18<t<T+.9): continue
        who=P['mem'].get(e[1],'?')[:5]
        if e[1]==hl and e[2:4]==('damage','taken'): print(f"{t:.1f} HIT {y['source'][:12]} {y['spell']} orig {y['original']//1000} lost {y['health_removed']//1000} hp {y['hp']*100//y['max_hp']}% abs {y['absorbs']}")
        elif e[1]==hl and e[2:4]==('metrics','aura') and y['spell'] in(498,642,31821,6940,432496,432607,1307578,97463,145629,1242869,54149): print(f"{t:.1f}   aura {y['what']} {y['spell']}")
        elif e[3] in('defensive_order','external_order','external_cast','defensive_hit') and (e[1]==hl or str(hl) in str(y)): print(f"{t:.1f}   {who} {e[2]}/{e[3]}",{k:(round(v,1) if isinstance(v,float) else v) for k,v in y.items() if v not in('',None)})
        elif e[1]==hl and e[2:4]==('rotation','cast_verified'): print(f"{t:.1f}   cast {y['spell']} -> {str(y.get('target'))[:10]}")
