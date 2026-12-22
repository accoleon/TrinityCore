from common import *
for P in parties():
    if P['lv']!=24: continue
    hz=[e for e in P['enc'] if 'Hoard' in e[0]]; T=hz[0][1]
    print('==',P['s'],ARM[P['s']],round(T))
    for t,g,k,p,x,y in P['ev']:
        if T-500<t<T+5:
            d=J(p)
            if k in('pull.carry',) or (k in('pull.route_pull',)) or k in ('gate.pick','gate.use','gate.done','recovery.resume','pull.prepull','death.died','pull.healer_hold','run.keystone_forces','controller.lust_schedule'):
                for z in('group','instance_id','x','y','z','map'): d.pop(z,None)
                print(f"  {t-T:7.1f} {P['M'].get(g)} {k} {json.dumps(d)[:260]}")
