from w import *
for p,u,a,b in(('ba',377,148,200),('bc',379,174,236),('bb',436,326,392)):
    P=next(mj.load('qf/p',[p]));n=C.Counter();ex={};hexu='%010X'%u
    for t,g,f,y,d,x,z in P['ev']:
        if not a<=t<=b: continue
        j=json.dumps(d)
        if d.get('guid')==u or d.get('caster_guid')==u or d.get('target_guid')==u or hexu in j:
            if f in('damage',):continue
            k=(P['mem'].get(g,'-')[:4],f,y,str(d.get('what') or d.get('result') or d.get('state') or '')[:18],str(d.get('why') or d.get('reason') or '')[:24]);n[k]+=1
            ex.setdefault(k,(round(t),{q:(round(v,1) if isinstance(v,float) else v) for q,v in d.items() if q in('x','y','caster_x','caster_y','tank_yd','yd','picker','kind','nearest_yd','nearest','target_x','target_y','distance')}))
    print('==',p,u)
    for k,v in n.most_common(16): print(v,k,ex[k])
    tk={v:k for k,v in P['mem'].items()}['Blood'];print([(round(t),round(x),round(z)) for t,g,f,y,d,x,z in P['ev'] if g==tk and x and a<=t<=b][::400])
